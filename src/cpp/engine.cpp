#include "engine.hpp"
#include <iostream>
#include <chrono>

namespace ts_engine {

Engine::Engine(const std::string& db_path, size_t queue_capacity, uint64_t window_size_ms) {
    queue_ = std::make_unique<RingBuffer<RawMetric>>(queue_capacity);
    db_ = std::make_unique<StorageDB>(db_path);
    db_->initialize_schema();
    aggregator_ = std::make_unique<Aggregator>(window_size_ms);

    worker_thread_ = std::jthread(&Engine::worker_loop, this);
}

Engine::~Engine() {
    shutdown();
}

void Engine::shutdown() {
    if (running_.load()) {
        running_.store(false);
        if (worker_thread_.joinable()) {
            worker_thread_.join();
        }
    }
}

bool Engine::ingest(uint64_t timestamp_ms, uint32_t metric_id, double value) {
    return queue_->push(RawMetric{timestamp_ms, metric_id, value});
}

size_t Engine::get_db_record_count() const {
    return db_->get_record_count();
}

void Engine::worker_loop() {
    while (running_.load(std::memory_order_relaxed)) {
        auto item = queue_->pop();
        if (!item) {
            // Buffer empty, yield to avoid pegging CPU 100%
            std::this_thread::yield();
            continue;
        }

        bool window_finished = aggregator_->process(*item);
        if (window_finished) {
            auto batch = aggregator_->finalize_window();
            db_->insert_batch(batch);
            
            // Re-process the metric that triggered the window switch
            aggregator_->process(*item);
        }
    }

    // Drain the queue on shutdown
    auto item = queue_->pop();
    while (item) {
        bool window_finished = aggregator_->process(*item);
        if (window_finished) {
            auto batch = aggregator_->finalize_window();
            db_->insert_batch(batch);
            aggregator_->process(*item);
        }
        item = queue_->pop();
    }
    
    // Finalize whatever is left in the aggregator
    auto final_batch = aggregator_->finalize_window();
    db_->insert_batch(final_batch);
}

} // namespace ts_engine
