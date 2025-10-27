#include "MatchingEngine.h"
#include "PerformanceMonitor.h"
#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <iomanip>
#include <vector>

using namespace HFT;

class LatencyBenchmark {
private:
    MatchingEngine& engine_;
    std::mt19937 rng_;
    std::atomic<uint64_t> order_counter_{1};
    
public:
    LatencyBenchmark(MatchingEngine& engine) 
        : engine_(engine), rng_(std::random_device{}()) {}
    
    void runThroughputBenchmark() {
        std::cout << "\n=== Throughput Benchmark ===" << std::endl;
        
        const size_t NUM_ORDERS = 1000000;
        const std::string SYMBOL = "BENCH";
        engine_.addSymbol(SYMBOL);
        
        // Generate orders in batches
        std::cout << "Generating " << NUM_ORDERS << " orders..." << std::endl;
        
        auto start = std::chrono::steady_clock::now();
        
        // Multi-threaded order generation
        std::vector<std::thread> threads;
        const int NUM_THREADS = 8;
        
        for (int t = 0; t < NUM_THREADS; ++t) {
            threads.emplace_back([this, NUM_ORDERS, NUM_THREADS, SYMBOL, t]() {
                size_t orders_per_thread = NUM_ORDERS / NUM_THREADS;
                
                std::uniform_int_distribution<Order::Price> price_dist(10000, 11000);
                std::uniform_int_distribution<Order::Quantity> qty_dist(100, 1000);
                std::uniform_int_distribution<int> side_dist(0, 1);
                
                for (size_t i = 0; i < orders_per_thread; ++i) {
                    Order::OrderId id = order_counter_.fetch_add(1);
                    Side side = (side_dist(rng_) == 0) ? Side::BUY : Side::SELL;
                    Order::Price price = price_dist(rng_);
                    Order::Quantity quantity = qty_dist(rng_);
                    
                    auto order = std::make_shared<Order>(
                        id, SYMBOL, side, OrderType::LIMIT, quantity, price
                    );
                    
                    engine_.submitOrder(order);
                }
            });
        }
        
        // Wait for all threads to complete
        for (auto& t : threads) {
            t.join();
        }
        
        // Wait for processing to complete
        std::this_thread::sleep_for(std::chrono::seconds(5));
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration<double>(end - start).count();
        
        auto stats = engine_.getStats();
        
        std::cout << "Results:" << std::endl;
        std::cout << "  Duration: " << std::fixed << std::setprecision(2) << duration << " seconds" << std::endl;
        std::cout << "  Orders processed: " << stats.total_orders_processed << std::endl;
        std::cout << "  Throughput: " << std::fixed << std::setprecision(0) << stats.orders_per_second << " orders/sec" << std::endl;
        std::cout << "  Avg Latency: " << std::fixed << std::setprecision(2) << stats.avg_latency_ns / 1000.0 << " μs" << std::endl;
        std::cout << "  P99 Latency: " << std::fixed << std::setprecision(2) << stats.p99_latency_ns / 1000.0 << " μs" << std::endl;
    }
    
    void runLatencyBenchmark() {
        std::cout << "\n=== Latency Benchmark ===" << std::endl;
        
        const size_t NUM_SAMPLES = 10000;
        const std::string SYMBOL = "LATENCY_TEST";
        engine_.addSymbol(SYMBOL);
        
        std::vector<std::chrono::nanoseconds> latencies;
        latencies.reserve(NUM_SAMPLES);
        
        std::cout << "Measuring latency for " << NUM_SAMPLES << " individual orders..." << std::endl;
        
        std::uniform_int_distribution<Order::Price> price_dist(10000, 11000);
        std::uniform_int_distribution<Order::Quantity> qty_dist(100, 1000);
        
        for (size_t i = 0; i < NUM_SAMPLES; ++i) {
            Order::OrderId id = order_counter_.fetch_add(1);
            Order::Price price = price_dist(rng_);
            Order::Quantity quantity = qty_dist(rng_);
            
            auto order = std::make_shared<Order>(
                id, SYMBOL, Side::BUY, OrderType::LIMIT, quantity, price
            );
            
            auto start = std::chrono::steady_clock::now();
            engine_.submitOrder(order);
            
            // Small delay to ensure order processing
            std::this_thread::sleep_for(std::chrono::microseconds(10));
            
            auto end = std::chrono::steady_clock::now();
            latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start));
            
            // Periodic status
            if ((i + 1) % 1000 == 0) {
                std::cout << "  Processed " << (i + 1) << " orders..." << std::endl;
            }
        }
        
        // Calculate statistics
        std::sort(latencies.begin(), latencies.end());
        
        auto min_lat = latencies.front().count();
        auto max_lat = latencies.back().count();
        auto avg_lat = std::accumulate(latencies.begin(), latencies.end(), 0LL, 
                                     [](long long sum, const std::chrono::nanoseconds& ns) {
                                         return sum + ns.count();
                                     }) / latencies.size();
        
        auto p50_lat = latencies[latencies.size() * 0.50].count();
        auto p95_lat = latencies[latencies.size() * 0.95].count();
        auto p99_lat = latencies[latencies.size() * 0.99].count();
        auto p99_9_lat = latencies[latencies.size() * 0.999].count();
        
        std::cout << "\nLatency Results (microseconds):" << std::endl;
        std::cout << "  Min:  " << std::fixed << std::setprecision(2) << min_lat / 1000.0 << " μs" << std::endl;
        std::cout << "  Avg:  " << std::fixed << std::setprecision(2) << avg_lat / 1000.0 << " μs" << std::endl;
        std::cout << "  Max:  " << std::fixed << std::setprecision(2) << max_lat / 1000.0 << " μs" << std::endl;
        std::cout << "  P50:  " << std::fixed << std::setprecision(2) << p50_lat / 1000.0 << " μs" << std::endl;
        std::cout << "  P95:  " << std::fixed << std::setprecision(2) << p95_lat / 1000.0 << " μs" << std::endl;
        std::cout << "  P99:  " << std::fixed << std::setprecision(2) << p99_lat / 1000.0 << " μs" << std::endl;
        std::cout << "  P99.9:" << std::fixed << std::setprecision(2) << p99_9_lat / 1000.0 << " μs" << std::endl;
    }
    
    void runMatchingBenchmark() {
        std::cout << "\n=== Order Matching Benchmark ===" << std::endl;
        
        const std::string SYMBOL = "MATCH_TEST";
        engine_.addSymbol(SYMBOL);
        
        // Pre-populate order book with depth
        std::cout << "Creating market depth..." << std::endl;
        
        std::uniform_int_distribution<Order::Quantity> qty_dist(100, 1000);
        
        // Add buy orders (bids)
        for (int price = 10000; price >= 9500; price -= 10) {  // $100.00 down to $95.00
            for (int level = 0; level < 5; ++level) {
                Order::OrderId id = order_counter_.fetch_add(1);
                Order::Quantity qty = qty_dist(rng_);
                
                auto order = std::make_shared<Order>(
                    id, SYMBOL, Side::BUY, OrderType::LIMIT, qty, price
                );
                engine_.submitOrder(order);
            }
        }
        
        // Add sell orders (asks)
        for (int price = 10010; price <= 10500; price += 10) {  // $100.10 up to $105.00
            for (int level = 0; level < 5; ++level) {
                Order::OrderId id = order_counter_.fetch_add(1);
                Order::Quantity qty = qty_dist(rng_);
                
                auto order = std::make_shared<Order>(
                    id, SYMBOL, Side::SELL, OrderType::LIMIT, qty, price
                );
                engine_.submitOrder(order);
            }
        }
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // Now send aggressive orders that will match
        std::cout << "Sending market orders for matching..." << std::endl;
        
        std::atomic<uint64_t> match_count{0};
        engine_.setTradeCallback([&match_count](const Trade& trade) {
            match_count++;
        });
        
        const size_t NUM_MARKET_ORDERS = 10000;
        auto start = std::chrono::steady_clock::now();
        
        for (size_t i = 0; i < NUM_MARKET_ORDERS; ++i) {
            Order::OrderId id = order_counter_.fetch_add(1);
            Side side = (i % 2 == 0) ? Side::BUY : Side::SELL;  // Alternate sides
            Order::Quantity qty = qty_dist(rng_);
            
            auto order = std::make_shared<Order>(
                id, SYMBOL, side, OrderType::MARKET, qty, 0
            );
            engine_.submitOrder(order);
        }
        
        // Wait for all matches
        std::this_thread::sleep_for(std::chrono::seconds(3));
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration<double>(end - start).count();
        
        std::cout << "\nMatching Results:" << std::endl;
        std::cout << "  Market orders sent: " << NUM_MARKET_ORDERS << std::endl;
        std::cout << "  Trades executed: " << match_count.load() << std::endl;
        std::cout << "  Match rate: " << std::fixed << std::setprecision(2) << match_count.load() / duration << " matches/sec" << std::endl;
        std::cout << "  Avg time per match: " << std::fixed << std::setprecision(2) 
                  << (duration * 1000000.0) / match_count.load() << " μs" << std::endl;
    }
};

int main() {
    std::cout << "⚡ HFT Order Matching Engine - Performance Benchmark" << std::endl;
    std::cout << "===================================================" << std::endl;
    
    // Test different thread configurations
    std::vector<size_t> thread_configs = {1, 2, 4, 8};
    
    for (size_t num_threads : thread_configs) {
        std::cout << "\n🧵 Testing with " << num_threads << " worker thread(s)" << std::endl;
        std::cout << std::string(50, '-') << std::endl;
        
        MatchingEngine engine(num_threads);
        engine.start();
        
        LatencyBenchmark benchmark(engine);
        
        // Run benchmarks
        benchmark.runThroughputBenchmark();
        benchmark.runLatencyBenchmark();
        benchmark.runMatchingBenchmark();
        
        engine.stop();
        
        std::cout << "\n" << std::string(50, '=') << std::endl;
    }
    
    std::cout << "\n✅ Benchmark completed!" << std::endl;
    std::cout << "\nFor production HFT systems, consider:" << std::endl;
    std::cout << "- CPU thread pinning (taskset/SetThreadAffinityMask)" << std::endl;
    std::cout << "- Disabling frequency scaling" << std::endl;
    std::cout << "- Using huge pages for memory allocation" << std::endl;
    std::cout << "- RDMA networking for ultra-low latency" << std::endl;
    std::cout << "- Custom memory allocators" << std::endl;
    
    return 0;
}
