#pragma once

#include "metric.hpp"
#include "ring_buffer.hpp"
#include "aggregator.hpp"
#include "storage_db.hpp"
#include <thread>
#include <atomic>
#include <memory>
#include <string>

namespace ts_engine {

class Engine {
public:
    // capacity: max items in ring buffer
    // window_size_ms: time interval for tumbling window
    Engine(const std::string& db_path, size_t queue_capacity, uint64_t window_size_ms);
    ~Engine();

    // Prevent copying
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Called by Python to ingest telemetry
    bool ingest(uint64_t timestamp_ms, uint32_t metric_id, double value);

    // Stop the background worker thread gracefully
    void shutdown();

    size_t get_db_record_count() const;

private:
    std::unique_ptr<RingBuffer<RawMetric>> queue_;
    std::unique_ptr<StorageDB> db_;
    std::unique_ptr<Aggregator> aggregator_;

    std::atomic<bool> running_{true};
    std::jthread worker_thread_;

    void worker_loop();
};

} // namespace ts_engine
