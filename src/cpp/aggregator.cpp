#include "aggregator.hpp"
#include <algorithm>

namespace ts_engine {

Aggregator::Aggregator(uint64_t window_size_ms) : window_size_ms_(window_size_ms) {}

bool Aggregator::process(const RawMetric& metric) {
    if (current_window_start_ == 0) {
        // Initialize first window
        current_window_start_ = (metric.timestamp_ms / window_size_ms_) * window_size_ms_;
    }

    uint64_t metric_window_start = (metric.timestamp_ms / window_size_ms_) * window_size_ms_;

    if (metric_window_start > current_window_start_) {
        // We have moved past the current window.
        // Returning true signals the caller to call finalize_window().
        // Note: The caller must process this metric AGAIN after finalizing.
        return true;
    }

    // Ignore late arriving metrics for simplicity in this implementation
    if (metric_window_start < current_window_start_) {
        return false;
    }

    auto& agg = active_window_[metric.metric_id];
    if (agg.count == 0) {
        agg.window_start_ms = current_window_start_;
        agg.metric_id = metric.metric_id;
        agg.min_value = metric.value;
        agg.max_value = metric.value;
        agg.sum_value = metric.value;
        agg.count = 1;
    } else {
        agg.min_value = std::min(agg.min_value, metric.value);
        agg.max_value = std::max(agg.max_value, metric.value);
        agg.sum_value += metric.value;
        agg.count += 1;
    }

    return false;
}

std::vector<AggregatedMetric> Aggregator::finalize_window() {
    std::vector<AggregatedMetric> batch;
    batch.reserve(active_window_.size());
    for (const auto& [_, agg] : active_window_) {
        batch.push_back(agg);
    }
    
    active_window_.clear();
    // Move to the next window interval
    current_window_start_ += window_size_ms_;
    
    return batch;
}

} // namespace ts_engine
