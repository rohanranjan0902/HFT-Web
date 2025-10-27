#include "Order.h"

namespace HFT {

Order::Order(OrderId id, const std::string& symbol, Side side, OrderType type, 
             Quantity quantity, Price price)
    : id_(id)
    , symbol_(symbol)
    , side_(side)
    , type_(type)
    , quantity_(quantity)
    , remaining_quantity_(quantity)
    , price_(price)
    , timestamp_(std::chrono::steady_clock::now()) {
}

void Order::fillQuantity(Quantity filled) {
    if (filled > remaining_quantity_) {
        remaining_quantity_ = 0;
    } else {
        remaining_quantity_ -= filled;
    }
}

bool Order::operator<(const Order& other) const {
    // Price-time priority
    if (side_ == Side::BUY) {
        // Higher price has priority for buy orders
        if (price_ != other.price_) {
            return price_ < other.price_;  // Reverse for max-heap behavior
        }
    } else {
        // Lower price has priority for sell orders
        if (price_ != other.price_) {
            return price_ > other.price_;
        }
    }
    
    // Time priority (earlier orders first)
    return timestamp_ > other.timestamp_;  // Reverse for min-heap behavior
}

} // namespace HFT
