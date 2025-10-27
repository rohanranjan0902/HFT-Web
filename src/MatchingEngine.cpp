#include "MatchingEngine.h"
#include <iostream>

namespace HFT {

MatchingEngine::MatchingEngine(size_t num_worker_threads) 
    : num_workers_(num_worker_threads) {
    // Pre-create common symbols
    addSymbol("AAPL");
    addSymbol("MSFT");
    addSymbol("GOOGL");
    addSymbol("TSLA");
}

MatchingEngine::~MatchingEngine() {
    stop();
}

bool MatchingEngine::submitOrder(OrderPtr order) {
    if (!running_.load()) {
        return false;
    }
    
    auto start_time = std::chrono::steady_clock::now();
    
    // Clone the order to avoid ownership issues
    Order* order_copy = new Order(*order);
    
    if (!incoming_orders_.try_enqueue(order_copy)) {
        delete order_copy;
        return false;  // Queue full
    }
    
    return true;
}

bool MatchingEngine::cancelOrder(Order::OrderId order_id) {
    if (!running_.load()) {
        return false;
    }
    
    std::lock_guard<std::mutex> lock(order_tracking_mutex_);
    auto it = order_to_symbol_.find(order_id);
    if (it == order_to_symbol_.end()) {
        return false;  // Order not found
    }
    
    // Create a cancel order
    auto cancel_order = std::make_shared<Order>(
        order_id, it->second, Side::BUY, OrderType::CANCEL, 0, 0
    );
    
    return submitOrder(cancel_order);
}

void MatchingEngine::start() {
    if (running_.load()) {
        return;  // Already running
    }
    
    running_.store(true);
    perf_monitor_.reset();
    
    // Start worker threads
    for (size_t i = 0; i < num_workers_; ++i) {
        worker_threads_.emplace_back(&MatchingEngine::workerLoop, this, i);
    }
    
    std::cout << "MatchingEngine started with " << num_workers_ << " worker threads\n";
}

void MatchingEngine::stop() {
    if (!running_.load()) {
        return;  // Already stopped
    }
    
    running_.store(false);
    
    // Join all worker threads
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    worker_threads_.clear();
    std::cout << "MatchingEngine stopped\n";
}

OrderBook::BookSnapshot MatchingEngine::getBookSnapshot(const std::string& symbol, size_t depth) const {
    std::lock_guard<std::mutex> lock(order_books_mutex_);
    
    auto it = order_books_.find(symbol);
    if (it != order_books_.end()) {
        return it->second->getSnapshot(depth);
    }
    
    return OrderBook::BookSnapshot{};
}

Order::Price MatchingEngine::getBestBid(const std::string& symbol) const {
    std::lock_guard<std::mutex> lock(order_books_mutex_);
    
    auto it = order_books_.find(symbol);
    return (it != order_books_.end()) ? it->second->getBestBid() : 0;
}

Order::Price MatchingEngine::getBestAsk(const std::string& symbol) const {
    std::lock_guard<std::mutex> lock(order_books_mutex_);
    
    auto it = order_books_.find(symbol);
    return (it != order_books_.end()) ? it->second->getBestAsk() : 0;
}

void MatchingEngine::addSymbol(const std::string& symbol) {
    std::lock_guard<std::mutex> lock(order_books_mutex_);
    
    if (order_books_.find(symbol) == order_books_.end()) {
        order_books_[symbol] = std::make_unique<OrderBook>(symbol);
    }
}

void MatchingEngine::workerLoop(size_t worker_id) {
    Order* order;
    
    while (running_.load()) {
        if (incoming_orders_.try_dequeue(order)) {
            auto start_time = std::chrono::steady_clock::now();
            
            processOrder(std::shared_ptr<Order>(order));
            
            perf_monitor_.recordOrderLatency(start_time);
        } else {
            // No orders available, yield to avoid busy waiting
            std::this_thread::yield();
        }
    }
    
    // Process remaining orders during shutdown
    while (incoming_orders_.try_dequeue(order)) {
        processOrder(std::shared_ptr<Order>(order));
        delete order;
    }
}

void MatchingEngine::processOrder(OrderPtr order) {
    OrderBook* book = getOrderBook(order->getSymbol());
    if (!book) {
        publishOrderUpdate(order, false);
        return;
    }
    
    if (order->getType() == OrderType::CANCEL) {
        bool cancelled = book->cancelOrder(order->getId());
        
        if (cancelled) {
            std::lock_guard<std::mutex> lock(order_tracking_mutex_);
            order_to_symbol_.erase(order->getId());
        }
        
        publishOrderUpdate(order, cancelled);
        return;
    }
    
    // Process regular orders
    auto trades = book->addOrder(order);
    
    // Track order if not fully filled
    if (!order->isFullyFilled()) {
        std::lock_guard<std::mutex> lock(order_tracking_mutex_);
        order_to_symbol_[order->getId()] = order->getSymbol();
    }
    
    // Publish trades
    for (const auto& trade : trades) {
        publishTrade(trade);
        perf_monitor_.recordTrade();
    }
    
    // Publish order update
    publishOrderUpdate(order, true);
}

OrderBook* MatchingEngine::getOrderBook(const std::string& symbol) {
    std::lock_guard<std::mutex> lock(order_books_mutex_);
    
    auto it = order_books_.find(symbol);
    if (it != order_books_.end()) {
        return it->second.get();
    }
    
    // Auto-create order book for new symbols
    order_books_[symbol] = std::make_unique<OrderBook>(symbol);
    return order_books_[symbol].get();
}

void MatchingEngine::publishTrade(const Trade& trade) {
    if (trade_callback_) {
        trade_callback_(trade);
    }
}

void MatchingEngine::publishOrderUpdate(const OrderPtr& order, bool accepted) {
    if (order_callback_) {
        order_callback_(order, accepted);
    }
}

} // namespace HFT
