#pragma once

#include <atomic>
#include <vector>
#include <optional>
#include <cassert>

namespace ts_engine {

// A lock-free Single-Producer Single-Consumer (SPSC) ring buffer
template<typename T>
class RingBuffer {
public:
    explicit RingBuffer(size_t capacity) : capacity_(capacity), buffer_(capacity) {
        assert(capacity > 0);
    }

    // Producer calls this
    bool push(const T& item) {
        auto current_tail = tail_.load(std::memory_order_relaxed);
        auto next_tail = (current_tail + 1) % capacity_;
        
        // If buffer is full, drop or reject
        if (next_tail == head_.load(std::memory_order_acquire)) {
            return false; 
        }

        buffer_[current_tail] = item;
        tail_.store(next_tail, std::memory_order_release);
        return true;
    }

    // Consumer calls this
    std::optional<T> pop() {
        auto current_head = head_.load(std::memory_order_relaxed);
        
        if (current_head == tail_.load(std::memory_order_acquire)) {
            return std::nullopt; // Buffer empty
        }

        T item = buffer_[current_head];
        head_.store((current_head + 1) % capacity_, std::memory_order_release);
        return item;
    }

    size_t size() const {
        auto h = head_.load(std::memory_order_acquire);
        auto t = tail_.load(std::memory_order_acquire);
        if (t >= h) return t - h;
        return capacity_ - h + t;
    }

private:
    size_t capacity_;
    std::vector<T> buffer_;
    
    // alignas avoids false sharing between head and tail in caches
    alignas(64) std::atomic<size_t> head_{0};
    alignas(64) std::atomic<size_t> tail_{0};
};

} // namespace ts_engine
