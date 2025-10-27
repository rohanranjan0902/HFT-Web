#include "PerformanceMonitor.h"
#include <algorithm>
#include <vector>
#include <numeric>

namespace HFT {

PerformanceMonitor::PerformanceMonitor() 
    : start_time_(std::chrono::steady_clock::now())
    , last_stats_time_(start_time_)
    , last_cache_update_(start_time_) {
    
    // Initialize cached stats
    cached_stats_ = {};
    cached_stats_.measurement_start = start_time_;
    cached_stats_.last_update = start_time_;
}

void PerformanceMonitor::recordOrderLatency(std::chrono::steady_clock::time_point start_time) {
    auto end_time = std::chrono::steady_clock::now();
    auto latency_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();
    
    // Store latency sample (circular buffer)
    size_t index = sample_index_.fetch_add(1) % MAX_LATENCY_SAMPLES;
    latency_samples_[index] = static_cast<uint64_t>(latency_ns);
    
    // Update sample count (saturate at MAX_LATENCY_SAMPLES)
    size_t current_count = sample_count_.load();
    if (current_count < MAX_LATENCY_SAMPLES) {
        sample_count_.compare_exchange_weak(current_count, current_count + 1);
    }
    
    total_orders_.fetch_add(1);
}

void PerformanceMonitor::recordTrade() {
    total_trades_.fetch_add(1);
}

PerformanceStats PerformanceMonitor::getStats() const {
    auto now = std::chrono::steady_clock::now();
    
    // Update cached stats if needed
    if (now - last_cache_update_ > CACHE_UPDATE_INTERVAL) {
        updateCachedStats();
        last_cache_update_ = now;
    }
    
    return cached_stats_;
}

void PerformanceMonitor::reset() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    
    total_orders_.store(0);
    total_trades_.store(0);
    sample_index_.store(0);
    sample_count_.store(0);
    
    start_time_ = std::chrono::steady_clock::now();
    last_stats_time_ = start_time_;
    last_cache_update_ = start_time_;
    
    cached_stats_ = {};
    cached_stats_.measurement_start = start_time_;
    cached_stats_.last_update = start_time_;
}

double PerformanceMonitor::getCurrentOrderRate() const {
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double>(now - start_time_).count();
    
    if (duration > 0.0) {
        return static_cast<double>(total_orders_.load()) / duration;
    }
    
    return 0.0;
}

double PerformanceMonitor::getCurrentTradeRate() const {
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double>(now - start_time_).count();
    
    if (duration > 0.0) {
        return static_cast<double>(total_trades_.load()) / duration;
    }
    
    return 0.0;
}

uint64_t PerformanceMonitor::getRecentAverageLatency() const {
    size_t count = std::min(sample_count_.load(), static_cast<size_t>(1000));
    if (count == 0) return 0;
    
    uint64_t sum = 0;
    size_t current_index = sample_index_.load();
    
    for (size_t i = 0; i < count; ++i) {
        size_t index = (current_index - i - 1) % MAX_LATENCY_SAMPLES;
        sum += latency_samples_[index];
    }
    
    return sum / count;
}

void PerformanceMonitor::updateCachedStats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double>(now - start_time_).count();
    
    cached_stats_.total_orders_processed = total_orders_.load();
    cached_stats_.total_trades_executed = total_trades_.load();
    cached_stats_.measurement_start = start_time_;
    cached_stats_.last_update = now;
    
    if (duration > 0.0) {
        cached_stats_.orders_per_second = cached_stats_.total_orders_processed / duration;
        cached_stats_.trades_per_second = cached_stats_.total_trades_executed / duration;
    } else {
        cached_stats_.orders_per_second = 0.0;
        cached_stats_.trades_per_second = 0.0;
    }
    
    // Calculate latency statistics
    size_t sample_count = sample_count_.load();
    if (sample_count > 0) {
        std::vector<uint64_t> samples;
        samples.reserve(sample_count);
        
        // Copy samples for analysis
        size_t actual_samples = std::min(sample_count, MAX_LATENCY_SAMPLES);
        for (size_t i = 0; i < actual_samples; ++i) {
            samples.push_back(latency_samples_[i]);
        }
        
        // Sort for percentile calculation
        std::sort(samples.begin(), samples.end());
        
        // Calculate basic statistics
        cached_stats_.min_latency_ns = samples.front();
        cached_stats_.max_latency_ns = samples.back();
        
        uint64_t sum = std::accumulate(samples.begin(), samples.end(), 0ULL);
        cached_stats_.avg_latency_ns = sum / samples.size();
        
        // Calculate percentiles
        calculatePercentiles(samples, cached_stats_);
    } else {
        // No samples available
        cached_stats_.min_latency_ns = 0;
        cached_stats_.max_latency_ns = 0;
        cached_stats_.avg_latency_ns = 0;
        cached_stats_.p50_latency_ns = 0;
        cached_stats_.p95_latency_ns = 0;
        cached_stats_.p99_latency_ns = 0;
        cached_stats_.p99_9_latency_ns = 0;
    }
}

void PerformanceMonitor::calculatePercentiles(std::vector<uint64_t>& sorted_samples, 
                                             PerformanceStats& stats) const {
    if (sorted_samples.empty()) {
        stats.p50_latency_ns = 0;
        stats.p95_latency_ns = 0;
        stats.p99_latency_ns = 0;
        stats.p99_9_latency_ns = 0;
        return;
    }
    
    size_t n = sorted_samples.size();
    
    // Calculate percentile indices
    auto p50_idx = static_cast<size_t>(0.50 * (n - 1));
    auto p95_idx = static_cast<size_t>(0.95 * (n - 1));
    auto p99_idx = static_cast<size_t>(0.99 * (n - 1));
    auto p99_9_idx = static_cast<size_t>(0.999 * (n - 1));
    
    stats.p50_latency_ns = sorted_samples[p50_idx];
    stats.p95_latency_ns = sorted_samples[p95_idx];
    stats.p99_latency_ns = sorted_samples[p99_idx];
    stats.p99_9_latency_ns = sorted_samples[p99_9_idx];
}

} // namespace HFT
