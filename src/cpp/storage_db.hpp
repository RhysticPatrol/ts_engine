#pragma once

#include "metric.hpp"
#include <string>
#include <vector>
#include <sqlite3.h>

namespace ts_engine {

class StorageDB {
public:
    explicit StorageDB(const std::string& db_path);
    ~StorageDB();

    // Prevent copy
    StorageDB(const StorageDB&) = delete;
    StorageDB& operator=(const StorageDB&) = delete;

    void initialize_schema();
    
    // Batch insert aggregated metrics
    void insert_batch(const std::vector<AggregatedMetric>& batch);

    // Get number of records
    size_t get_record_count() const;

private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* insert_stmt_ = nullptr;

    void execute_query(const std::string& query);
};

} // namespace ts_engine
