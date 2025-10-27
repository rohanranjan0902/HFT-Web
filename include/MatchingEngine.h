#pragma once

#include "Order.h"
#include "OrderBook.h"
#include "LockFreeQueue.h"
#include "PerformanceMonitor.h"
#include <unordered_map>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>

namespace HFT {

class MatchingEngine {
public:
    using TradeCallback = std::function<void(const Trade&)>;
    using OrderCallback = std::function<void(const OrderPtr&, bool /*accepted*/)>;
    
    explicit MatchingEngine(size_t num_worker_threads = 1);
    ~MatchingEngine();
    
    // Core operations
    bool submitOrder(OrderPtr order);
    bool cancelOrder(Order::OrderId order_id);
    
    // Callbacks
    void setTradeCallback(TradeCallback callback) { trade_callback_ = std::move(callback); }
    void setOrderCallback(OrderCallback callback) { order_callback_ = std::move(callback); }
    
    // Control
    void start();
    void stop();
    bool isRunning() const { return running_.load(); }
    
    // Statistics
    PerformanceStats getStats() const { return perf_monitor_.getStats(); }
    void resetStats() { perf_monitor_.reset(); }
    
    // Market data
    OrderBook::BookSnapshot getBookSnapshot(const std::string& symbol, size_t depth = 10) const;
    Order::Price getBestBid(const std::string& symbol) const;
    Order::Price getBestAsk(const std::string& symbol) const;
    
    // Add new symbol support
    void addSymbol(const std::string& symbol);
    
private:
    // Threading
    std::atomic<bool> running_{false};
    std::vector<std::thread> worker_threads_;
    size_t num_workers_;
    
    // Order processing
    LockFreeQueue<Order> incoming_orders_;
    
    // Order books per symbol
    mutable std::mutex order_books_mutex_;
    std::unordered_map<std::string, std::unique_ptr<OrderBook>> order_books_;
    
    // Callbacks
    TradeCallback trade_callback_;
    OrderCallback order_callback_;
    
    // Performance monitoring
    mutable PerformanceMonitor perf_monitor_;
    
    // Worker functions
    void workerLoop(size_t worker_id);
    void processOrder(OrderPtr order);
    void processCancel(Order::OrderId order_id, const std::string& symbol);
    
    // Helper functions
    OrderBook* getOrderBook(const std::string& symbol);
    void publishTrade(const Trade& trade);
    void publishOrderUpdate(const OrderPtr& order, bool accepted);
    
    // Order tracking for cancellation
    mutable std::mutex order_tracking_mutex_;
    std::unordered_map<Order::OrderId, std::string> order_to_symbol_;
};

} // namespace HFT
