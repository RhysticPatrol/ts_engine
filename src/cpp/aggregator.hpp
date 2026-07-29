#pragma once

#include "metric.hpp"
#include <unordered_map>
#include <vector>

namespace ts_engine {

class Aggregator {
public:
    explicit Aggregator(uint64_t window_size_ms);

    // Process a single raw metric. Returns true if a window was finalized.
    bool process(const RawMetric& metric);

    // Finalize the current window and return the aggregated batch.
    std::vector<AggregatedMetric> finalize_window();

private:
    uint64_t window_size_ms_;
    uint64_t current_window_start_ = 0;
    
    // metric_id -> AggregatedMetric
    std::unordered_map<uint32_t, AggregatedMetric> active_window_;
};

} // namespace ts_engine
