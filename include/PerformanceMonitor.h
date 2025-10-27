#pragma once

#include <chrono>
#include <atomic>
#include <array>
#include <mutex>
#include <vector>

namespace HFT {

struct PerformanceStats {
    uint64_t total_orders_processed;
    uint64_t total_trades_executed;
    double orders_per_second;
    double trades_per_second;
    
    // Latency statistics (in nanoseconds)
    uint64_t min_latency_ns;
    uint64_t max_latency_ns;
    uint64_t avg_latency_ns;
    
    // Percentile latencies
    uint64_t p50_latency_ns;
    uint64_t p95_latency_ns;
    uint64_t p99_latency_ns;
    uint64_t p99_9_latency_ns;
    
    std::chrono::steady_clock::time_point measurement_start;
    std::chrono::steady_clock::time_point last_update;
};

class PerformanceMonitor {
public:
    static constexpr size_t MAX_LATENCY_SAMPLES = 100000;
    
    PerformanceMonitor();
    
    void recordOrderLatency(std::chrono::steady_clock::time_point start_time);
    void recordTrade();
    
    PerformanceStats getStats() const;
    void reset();
    
    // Real-time metrics
    double getCurrentOrderRate() const;
    double getCurrentTradeRate() const;
    uint64_t getRecentAverageLatency() const;  // Last 1000 samples
    
private:
    mutable std::mutex stats_mutex_;
    
    // Counters
    std::atomic<uint64_t> total_orders_{0};
    std::atomic<uint64_t> total_trades_{0};
    
    // Latency tracking
    std::array<uint64_t, MAX_LATENCY_SAMPLES> latency_samples_;
    std::atomic<size_t> sample_index_{0};
    std::atomic<size_t> sample_count_{0};
    
    // Timing
    std::chrono::steady_clock::time_point start_time_;
    mutable std::chrono::steady_clock::time_point last_stats_time_;
    
    // Cached stats (updated periodically)
    mutable PerformanceStats cached_stats_;
    mutable std::chrono::steady_clock::time_point last_cache_update_;
    static constexpr std::chrono::milliseconds CACHE_UPDATE_INTERVAL{100};
    
    void updateCachedStats() const;
    void calculatePercentiles(std::vector<uint64_t>& sorted_samples, PerformanceStats& stats) const;
};

} // namespace HFT
