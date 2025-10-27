#include "MatchingEngine.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <random>
#include <iomanip>

using namespace HFT;

class MarketSimulator {
private:
    MatchingEngine& engine_;
    std::mt19937 rng_;
    std::uniform_int_distribution<Order::OrderId> id_dist_;
    std::uniform_int_distribution<Order::Price> price_dist_;
    std::uniform_int_distribution<Order::Quantity> qty_dist_;
    std::uniform_int_distribution<int> side_dist_;
    std::uniform_int_distribution<int> type_dist_;
    
    std::vector<std::string> symbols_ = {"AAPL", "MSFT", "GOOGL", "TSLA"};
    std::uniform_int_distribution<size_t> symbol_dist_;
    
    std::atomic<uint64_t> order_counter_{1};
    
public:
    MarketSimulator(MatchingEngine& engine) 
        : engine_(engine)
        , rng_(std::random_device{}())
        , id_dist_(1, 1000000)
        , price_dist_(10000, 15000)  // $100.00 to $150.00 in cents
        , qty_dist_(100, 10000)
        , side_dist_(0, 1)
        , type_dist_(0, 2)  // 0: MARKET (20%), 1-2: LIMIT (80%)
        , symbol_dist_(0, symbols_.size() - 1) {
    }
    
    void generateOrders(size_t num_orders, std::chrono::milliseconds delay = std::chrono::milliseconds(0)) {
        for (size_t i = 0; i < num_orders; ++i) {
            auto order = createRandomOrder();
            engine_.submitOrder(order);
            
            if (delay.count() > 0) {
                std::this_thread::sleep_for(delay);
            }
        }
    }
    
private:
    OrderPtr createRandomOrder() {
        Order::OrderId id = order_counter_.fetch_add(1);
        std::string symbol = symbols_[symbol_dist_(rng_)];
        Side side = (side_dist_(rng_) == 0) ? Side::BUY : Side::SELL;
        OrderType type = (type_dist_(rng_) == 0) ? OrderType::MARKET : OrderType::LIMIT;
        Order::Quantity quantity = qty_dist_(rng_);
        Order::Price price = (type == OrderType::MARKET) ? 0 : price_dist_(rng_);
        
        return std::make_shared<Order>(id, symbol, side, type, quantity, price);
    }
};

void printStats(const PerformanceStats& stats) {
    std::cout << "\n=== Performance Statistics ===" << std::endl;
    std::cout << "Total Orders: " << stats.total_orders_processed << std::endl;
    std::cout << "Total Trades: " << stats.total_trades_executed << std::endl;
    std::cout << "Orders/sec: " << std::fixed << std::setprecision(2) << stats.orders_per_second << std::endl;
    std::cout << "Trades/sec: " << std::fixed << std::setprecision(2) << stats.trades_per_second << std::endl;
    
    std::cout << "\n--- Latency Statistics (microseconds) ---" << std::endl;
    std::cout << "Min: " << stats.min_latency_ns / 1000.0 << " μs" << std::endl;
    std::cout << "Avg: " << stats.avg_latency_ns / 1000.0 << " μs" << std::endl;
    std::cout << "Max: " << stats.max_latency_ns / 1000.0 << " μs" << std::endl;
    std::cout << "P50: " << stats.p50_latency_ns / 1000.0 << " μs" << std::endl;
    std::cout << "P95: " << stats.p95_latency_ns / 1000.0 << " μs" << std::endl;
    std::cout << "P99: " << stats.p99_latency_ns / 1000.0 << " μs" << std::endl;
    std::cout << "P99.9: " << stats.p99_9_latency_ns / 1000.0 << " μs" << std::endl;
}

void printOrderBook(const MatchingEngine& engine, const std::string& symbol) {
    auto snapshot = engine.getBookSnapshot(symbol, 5);
    
    std::cout << "\n=== Order Book: " << symbol << " ===" << std::endl;
    std::cout << "Timestamp: " << std::chrono::duration_cast<std::chrono::milliseconds>(
        snapshot.timestamp.time_since_epoch()).count() << "ms" << std::endl;
    
    std::cout << "\nAsks (Sell Orders):" << std::endl;
    for (auto it = snapshot.asks.rbegin(); it != snapshot.asks.rend(); ++it) {
        std::cout << "  $" << std::fixed << std::setprecision(2) 
                 << it->first / 100.0 << " x " << it->second << std::endl;
    }
    
    Order::Price bestBid = engine.getBestBid(symbol);
    Order::Price bestAsk = engine.getBestAsk(symbol);
    if (bestBid > 0 && bestAsk > 0) {
        std::cout << "\nSpread: $" << std::fixed << std::setprecision(2) 
                 << (bestAsk - bestBid) / 100.0 << std::endl;
    }
    
    std::cout << "\nBids (Buy Orders):" << std::endl;
    for (const auto& [price, quantity] : snapshot.bids) {
        std::cout << "  $" << std::fixed << std::setprecision(2) 
                 << price / 100.0 << " x " << quantity << std::endl;
    }
}

int main() {
    std::cout << "🚀 HFT Order Matching Engine Demo" << std::endl;
    std::cout << "=================================" << std::endl;
    
    // Create matching engine with 4 worker threads
    MatchingEngine engine(4);
    
    // Set up callbacks
    std::atomic<uint64_t> trade_count{0};
    std::atomic<uint64_t> order_count{0};
    
    engine.setTradeCallback([&trade_count](const Trade& trade) {
        trade_count++;
        if (trade_count % 1000 == 0) {
            std::cout << "Executed trade #" << trade_count 
                     << " - " << trade.symbol 
                     << " $" << std::fixed << std::setprecision(2) << trade.price / 100.0
                     << " x " << trade.quantity << std::endl;
        }
    });
    
    engine.setOrderCallback([&order_count](const OrderPtr& order, bool accepted) {
        order_count++;
        if (!accepted && order_count % 1000 == 0) {
            std::cout << "Order #" << order->getId() << " rejected" << std::endl;
        }
    });
    
    // Start the engine
    engine.start();
    
    // Create market simulator
    MarketSimulator simulator(engine);
    
    std::cout << "\nGenerating initial market depth..." << std::endl;
    simulator.generateOrders(10000);  // Initial liquidity
    
    // Wait for processing
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // Show order book
    printOrderBook(engine, "AAPL");
    
    std::cout << "\nRunning high-frequency trading simulation..." << std::endl;
    auto start_time = std::chrono::steady_clock::now();
    
    // Simulate high-frequency trading
    const size_t NUM_ORDERS = 100000;
    std::vector<std::thread> generator_threads;
    
    // Launch multiple order generators
    for (int i = 0; i < 4; ++i) {
        generator_threads.emplace_back([&simulator, NUM_ORDERS]() {
            simulator.generateOrders(NUM_ORDERS / 4);
        });
    }
    
    // Monitor performance in real-time
    std::thread monitor_thread([&engine, &start_time]() {
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            auto stats = engine.getStats();
            
            if (stats.total_orders_processed > 0) {
                std::cout << "\nReal-time: " 
                         << stats.total_orders_processed << " orders, "
                         << stats.total_trades_executed << " trades, "
                         << std::fixed << std::setprecision(0) << stats.orders_per_second << " ops/sec, "
                         << std::fixed << std::setprecision(1) << stats.avg_latency_ns / 1000.0 << "μs avg latency"
                         << std::endl;
            }
            
            // Check if simulation is done
            auto elapsed = std::chrono::steady_clock::now() - start_time;
            if (elapsed > std::chrono::seconds(30)) break;  // Max 30 seconds
        }
    });
    
    // Wait for generators to finish
    for (auto& t : generator_threads) {
        t.join();
    }
    
    // Let remaining orders process
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
    monitor_thread.detach();
    
    // Final statistics
    auto stats = engine.getStats();
    printStats(stats);
    
    // Show final order books
    for (const std::string& symbol : {"AAPL", "MSFT", "GOOGL", "TSLA"}) {
        printOrderBook(engine, symbol);
    }
    
    // Stop the engine
    engine.stop();
    
    std::cout << "\n✅ Simulation completed successfully!" << std::endl;
    std::cout << "Total Trades Executed: " << trade_count.load() << std::endl;
    
    return 0;
}
