#pragma once

#include "Order.h"
#include <map>
#include <queue>
#include <unordered_map>
#include <vector>
#include <memory>

namespace HFT {

struct Trade {
    Order::OrderId buy_order_id;
    Order::OrderId sell_order_id;
    Order::Price price;
    Order::Quantity quantity;
    std::chrono::steady_clock::time_point timestamp;
    std::string symbol;
};

class PriceLevel {
public:
    PriceLevel(Order::Price price) : price_(price), total_quantity_(0) {}
    
    void addOrder(OrderPtr order);
    void removeOrder(Order::OrderId order_id);
    OrderPtr getNextOrder();
    
    Order::Price getPrice() const noexcept { return price_; }
    Order::Quantity getTotalQuantity() const noexcept { return total_quantity_; }
    size_t getOrderCount() const noexcept { return orders_.size(); }
    bool isEmpty() const noexcept { return orders_.empty(); }
    
    // Fill quantity from this price level
    Order::Quantity fillQuantity(Order::Quantity requested_quantity, std::vector<Trade>& trades);
    
private:
    Order::Price price_;
    Order::Quantity total_quantity_;
    std::queue<OrderPtr> orders_;  // FIFO for time priority
    std::unordered_map<Order::OrderId, OrderPtr> order_lookup_;
};

class OrderBook {
public:
    explicit OrderBook(const std::string& symbol);
    
    // Core operations
    std::vector<Trade> addOrder(OrderPtr order);
    bool cancelOrder(Order::OrderId order_id);
    
    // Market data
    Order::Price getBestBid() const;
    Order::Price getBestAsk() const;
    Order::Quantity getBidQuantity(Order::Price price) const;
    Order::Quantity getAskQuantity(Order::Price price) const;
    
    // Statistics
    size_t getTotalBidLevels() const { return bid_levels_.size(); }
    size_t getTotalAskLevels() const { return ask_levels_.size(); }
    const std::string& getSymbol() const { return symbol_; }
    
    // Market data snapshot
    struct BookSnapshot {
        std::vector<std::pair<Order::Price, Order::Quantity>> bids;
        std::vector<std::pair<Order::Price, Order::Quantity>> asks;
        std::chrono::steady_clock::time_point timestamp;
    };
    
    BookSnapshot getSnapshot(size_t depth = 10) const;
    
private:
    std::string symbol_;
    
    // Price levels - using maps for O(log n) operations
    // For even better performance, consider using custom data structures
    std::map<Order::Price, std::unique_ptr<PriceLevel>, std::greater<Order::Price>> bid_levels_;  // Descending
    std::map<Order::Price, std::unique_ptr<PriceLevel>, std::less<Order::Price>> ask_levels_;     // Ascending
    
    // Order tracking
    std::unordered_map<Order::OrderId, std::pair<Side, Order::Price>> order_location_;
    
    // Matching logic
    std::vector<Trade> matchMarketOrder(OrderPtr order);
    std::vector<Trade> matchLimitOrder(OrderPtr order);
    std::vector<Trade> executeMatches(OrderPtr aggressive_order, bool is_buy_aggressive);
    
    void cleanupEmptyLevel(Side side, Order::Price price);
};

} // namespace HFT
