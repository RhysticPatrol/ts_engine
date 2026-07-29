#pragma once

#include <string>
#include <cstdint>

namespace ts_engine {

struct RawMetric {
    uint64_t timestamp_ms; // Milliseconds since epoch
    uint32_t metric_id;    // Integer ID for the metric (e.g. 1 = CPU, 2 = RAM)
    double value;          // The value of the metric
};

struct AggregatedMetric {
    uint64_t window_start_ms; // Start time of the tumbling window
    uint32_t metric_id;       
    double min_value;
    double max_value;
    double sum_value;
    uint32_t count;
    
    double avg_value() const {
        return count == 0 ? 0.0 : (sum_value / count);
    }
};

} // namespace ts_engine
