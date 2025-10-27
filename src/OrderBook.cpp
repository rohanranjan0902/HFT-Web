#include "OrderBook.h"
#include <algorithm>

namespace HFT {

// PriceLevel implementation
void PriceLevel::addOrder(OrderPtr order) {
    orders_.push(order);
    order_lookup_[order->getId()] = order;
    total_quantity_ += order->getRemainingQuantity();
}

void PriceLevel::removeOrder(Order::OrderId order_id) {
    auto it = order_lookup_.find(order_id);
    if (it != order_lookup_.end()) {
        total_quantity_ -= it->second->getRemainingQuantity();
        order_lookup_.erase(it);
        // Note: We don't remove from queue immediately for performance
        // The order will be skipped when processed
    }
}

OrderPtr PriceLevel::getNextOrder() {
    while (!orders_.empty()) {
        OrderPtr order = orders_.front();
        orders_.pop();
        
        // Check if order is still valid (not cancelled)
        if (order_lookup_.find(order->getId()) != order_lookup_.end()) {
            return order;
        }
    }
    return nullptr;
}

Order::Quantity PriceLevel::fillQuantity(Order::Quantity requested_quantity, std::vector<Trade>& trades) {
    Order::Quantity filled_total = 0;
    
    while (filled_total < requested_quantity && !orders_.empty()) {
        OrderPtr order = getNextOrder();
        if (!order) break;
        
        Order::Quantity available = order->getRemainingQuantity();
        Order::Quantity to_fill = std::min(requested_quantity - filled_total, available);
        
        if (to_fill > 0) {
            order->fillQuantity(to_fill);
            total_quantity_ -= to_fill;
            filled_total += to_fill;
            
            // Create trade record (will be filled by caller)
            trades.emplace_back();
            auto& trade = trades.back();
            trade.price = price_;
            trade.quantity = to_fill;
            trade.timestamp = std::chrono::steady_clock::now();
            
            if (order->isFullyFilled()) {
                order_lookup_.erase(order->getId());
            } else {
                // Put partially filled order back
                orders_.push(order);
            }
        }
    }
    
    return filled_total;
}

// OrderBook implementation
OrderBook::OrderBook(const std::string& symbol) : symbol_(symbol) {}

std::vector<Trade> OrderBook::addOrder(OrderPtr order) {
    std::vector<Trade> trades;
    
    if (order->getType() == OrderType::CANCEL) {
        cancelOrder(order->getId());
        return trades;
    }
    
    if (order->getType() == OrderType::MARKET) {
        trades = matchMarketOrder(order);
    } else if (order->getType() == OrderType::LIMIT) {
        trades = matchLimitOrder(order);
    }
    
    // Track order location for cancellation
    if (!order->isFullyFilled()) {
        order_location_[order->getId()] = {order->getSide(), order->getPrice()};
    }
    
    return trades;
}

bool OrderBook::cancelOrder(Order::OrderId order_id) {
    auto it = order_location_.find(order_id);
    if (it == order_location_.end()) {
        return false;  // Order not found
    }
    
    Side side = it->second.first;
    Order::Price price = it->second.second;
    
    if (side == Side::BUY) {
        auto level_it = bid_levels_.find(price);
        if (level_it != bid_levels_.end()) {
            level_it->second->removeOrder(order_id);
            if (level_it->second->isEmpty()) {
                bid_levels_.erase(level_it);
            }
        }
    } else {
        auto level_it = ask_levels_.find(price);
        if (level_it != ask_levels_.end()) {
            level_it->second->removeOrder(order_id);
            if (level_it->second->isEmpty()) {
                ask_levels_.erase(level_it);
            }
        }
    }
    
    order_location_.erase(it);
    return true;
}

Order::Price OrderBook::getBestBid() const {
    return bid_levels_.empty() ? 0 : bid_levels_.begin()->first;
}

Order::Price OrderBook::getBestAsk() const {
    return ask_levels_.empty() ? 0 : ask_levels_.begin()->first;
}

Order::Quantity OrderBook::getBidQuantity(Order::Price price) const {
    auto it = bid_levels_.find(price);
    return (it != bid_levels_.end()) ? it->second->getTotalQuantity() : 0;
}

Order::Quantity OrderBook::getAskQuantity(Order::Price price) const {
    auto it = ask_levels_.find(price);
    return (it != ask_levels_.end()) ? it->second->getTotalQuantity() : 0;
}

OrderBook::BookSnapshot OrderBook::getSnapshot(size_t depth) const {
    BookSnapshot snapshot;
    snapshot.timestamp = std::chrono::steady_clock::now();
    
    // Collect bids (highest price first)
    size_t count = 0;
    for (const auto& [price, level] : bid_levels_) {
        if (count >= depth) break;
        snapshot.bids.emplace_back(price, level->getTotalQuantity());
        ++count;
    }
    
    // Collect asks (lowest price first)
    count = 0;
    for (const auto& [price, level] : ask_levels_) {
        if (count >= depth) break;
        snapshot.asks.emplace_back(price, level->getTotalQuantity());
        ++count;
    }
    
    return snapshot;
}

std::vector<Trade> OrderBook::matchMarketOrder(OrderPtr order) {
    std::vector<Trade> trades;
    
    if (order->getSide() == Side::BUY) {
        // Buy market order matches against ask levels (ascending price)
        for (auto& [price, level] : ask_levels_) {
            if (order->isFullyFilled()) break;
            
            Order::Quantity needed = order->getRemainingQuantity();
            Order::Quantity filled = level->fillQuantity(needed, trades);
            order->fillQuantity(filled);
            
            // Set trade details
            for (size_t i = trades.size() - (filled > 0 ? 1 : 0); i < trades.size(); ++i) {
                trades[i].buy_order_id = order->getId();
                trades[i].symbol = symbol_;
            }
        }
    } else {
        // Sell market order matches against bid levels (descending price)
        for (auto& [price, level] : bid_levels_) {
            if (order->isFullyFilled()) break;
            
            Order::Quantity needed = order->getRemainingQuantity();
            Order::Quantity filled = level->fillQuantity(needed, trades);
            order->fillQuantity(filled);
            
            // Set trade details
            for (size_t i = trades.size() - (filled > 0 ? 1 : 0); i < trades.size(); ++i) {
                trades[i].sell_order_id = order->getId();
                trades[i].symbol = symbol_;
            }
        }
    }
    
    // Clean up empty levels
    cleanupEmptyLevel(order->getSide() == Side::BUY ? Side::SELL : Side::BUY, 0);
    
    return trades;
}

std::vector<Trade> OrderBook::matchLimitOrder(OrderPtr order) {
    std::vector<Trade> trades;
    
    if (order->getSide() == Side::BUY) {
        // Buy limit order matches against asks at or below limit price
        auto it = ask_levels_.begin();
        while (it != ask_levels_.end() && !order->isFullyFilled()) {
            Order::Price ask_price = it->first;
            if (ask_price > order->getPrice()) break;  // No more matches possible
            
            Order::Quantity needed = order->getRemainingQuantity();
            Order::Quantity filled = it->second->fillQuantity(needed, trades);
            order->fillQuantity(filled);
            
            // Set trade details
            for (size_t i = trades.size() - (filled > 0 ? 1 : 0); i < trades.size(); ++i) {
                trades[i].buy_order_id = order->getId();
                trades[i].symbol = symbol_;
            }
            
            if (it->second->isEmpty()) {
                it = ask_levels_.erase(it);
            } else {
                ++it;
            }
        }
        
        // Add remaining quantity to bid book
        if (!order->isFullyFilled()) {
            if (bid_levels_.find(order->getPrice()) == bid_levels_.end()) {
                bid_levels_[order->getPrice()] = std::make_unique<PriceLevel>(order->getPrice());
            }
            bid_levels_[order->getPrice()]->addOrder(order);
        }
    } else {
        // Sell limit order matches against bids at or above limit price
        auto it = bid_levels_.begin();
        while (it != bid_levels_.end() && !order->isFullyFilled()) {
            Order::Price bid_price = it->first;
            if (bid_price < order->getPrice()) break;  // No more matches possible
            
            Order::Quantity needed = order->getRemainingQuantity();
            Order::Quantity filled = it->second->fillQuantity(needed, trades);
            order->fillQuantity(filled);
            
            // Set trade details
            for (size_t i = trades.size() - (filled > 0 ? 1 : 0); i < trades.size(); ++i) {
                trades[i].sell_order_id = order->getId();
                trades[i].symbol = symbol_;
            }
            
            if (it->second->isEmpty()) {
                it = bid_levels_.erase(it);
            } else {
                ++it;
            }
        }
        
        // Add remaining quantity to ask book
        if (!order->isFullyFilled()) {
            if (ask_levels_.find(order->getPrice()) == ask_levels_.end()) {
                ask_levels_[order->getPrice()] = std::make_unique<PriceLevel>(order->getPrice());
            }
            ask_levels_[order->getPrice()]->addOrder(order);
        }
    }
    
    return trades;
}

void OrderBook::cleanupEmptyLevel(Side side, Order::Price price) {
    // This is called after matching to clean up empty levels
    // Implementation depends on which levels became empty during matching
    // For simplicity, we'll let the matching functions handle cleanup
}

} // namespace HFT
