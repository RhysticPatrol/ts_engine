#include "storage_db.hpp"
#include <stdexcept>
#include <iostream>

namespace ts_engine {

StorageDB::StorageDB(const std::string& db_path) {
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        std::string err_msg = "Failed to open SQLite database: ";
        err_msg += sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error(err_msg);
    }

    // Performance pragmas
    execute_query("PRAGMA journal_mode=WAL;");
    execute_query("PRAGMA synchronous=NORMAL;");
}

StorageDB::~StorageDB() {
    if (insert_stmt_) {
        sqlite3_finalize(insert_stmt_);
    }
    if (db_) {
        sqlite3_close(db_);
    }
}

void StorageDB::execute_query(const std::string& query) {
    char* err_msg = nullptr;
    if (sqlite3_exec(db_, query.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
        std::string err = err_msg;
        sqlite3_free(err_msg);
        throw std::runtime_error("SQLite query failed: " + err);
    }
}

void StorageDB::initialize_schema() {
    const std::string create_table_sql = R"(
        CREATE TABLE IF NOT EXISTS metrics (
            window_start_ms INTEGER,
            metric_id INTEGER,
            min_value REAL,
            max_value REAL,
            sum_value REAL,
            count INTEGER,
            PRIMARY KEY (window_start_ms, metric_id)
        );
    )";
    execute_query(create_table_sql);

    const char* insert_sql = "INSERT OR REPLACE INTO metrics (window_start_ms, metric_id, min_value, max_value, sum_value, count) VALUES (?, ?, ?, ?, ?, ?);";
    if (sqlite3_prepare_v2(db_, insert_sql, -1, &insert_stmt_, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare insert statement");
    }
}

void StorageDB::insert_batch(const std::vector<AggregatedMetric>& batch) {
    if (batch.empty()) return;

    execute_query("BEGIN TRANSACTION;");

    for (const auto& m : batch) {
        sqlite3_bind_int64(insert_stmt_, 1, m.window_start_ms);
        sqlite3_bind_int(insert_stmt_, 2, m.metric_id);
        sqlite3_bind_double(insert_stmt_, 3, m.min_value);
        sqlite3_bind_double(insert_stmt_, 4, m.max_value);
        sqlite3_bind_double(insert_stmt_, 5, m.sum_value);
        sqlite3_bind_int(insert_stmt_, 6, m.count);

        if (sqlite3_step(insert_stmt_) != SQLITE_DONE) {
            std::cerr << "Warning: failed to insert a metric row\n";
        }
        sqlite3_reset(insert_stmt_);
    }

    execute_query("COMMIT;");
}

size_t StorageDB::get_record_count() const {
    const char* sql = "SELECT COUNT(*) FROM metrics;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare count statement");
    }

    size_t count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return count;
}

} // namespace ts_engine
