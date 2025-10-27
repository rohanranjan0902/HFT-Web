#pragma once

#include <chrono>
#include <string>
#include <memory>

namespace HFT {

enum class OrderType {
    MARKET,
    LIMIT,
    CANCEL
};

enum class Side {
    BUY,
    SELL
};

class Order {
public:
    using OrderId = uint64_t;
    using Price = uint64_t;  // Price in fixed point (e.g., cents)
    using Quantity = uint64_t;
    using Timestamp = std::chrono::steady_clock::time_point;

    Order(OrderId id, const std::string& symbol, Side side, OrderType type, 
          Quantity quantity, Price price = 0);
    
    // Getters
    OrderId getId() const noexcept { return id_; }
    const std::string& getSymbol() const noexcept { return symbol_; }
    Side getSide() const noexcept { return side_; }
    OrderType getType() const noexcept { return type_; }
    Quantity getQuantity() const noexcept { return quantity_; }
    Quantity getRemainingQuantity() const noexcept { return remaining_quantity_; }
    Price getPrice() const noexcept { return price_; }
    Timestamp getTimestamp() const noexcept { return timestamp_; }
    
    // Operations
    void fillQuantity(Quantity filled);
    bool isFullyFilled() const noexcept { return remaining_quantity_ == 0; }
    
    // For priority queue ordering (price-time priority)
    bool operator<(const Order& other) const;
    
private:
    OrderId id_;
    std::string symbol_;
    Side side_;
    OrderType type_;
    Quantity quantity_;
    Quantity remaining_quantity_;
    Price price_;
    Timestamp timestamp_;
};

using OrderPtr = std::shared_ptr<Order>;

} // namespace HFT
