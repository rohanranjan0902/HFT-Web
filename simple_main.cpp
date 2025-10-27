#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <random>
#include <map>
#include <queue>
#include <memory>
#include <string>
#include <atomic>
#include <iomanip>

// Simple Order class
class Order {
public:
    using OrderId = uint64_t;
    using Price = uint64_t;
    using Quantity = uint64_t;

    Order(OrderId id, std::string symbol, bool is_buy, Quantity qty, Price price)
        : id_(id), symbol_(symbol), is_buy_(is_buy), quantity_(qty), remaining_qty_(qty), price_(price) {}

    OrderId getId() const { return id_; }
    std::string getSymbol() const { return symbol_; }
    bool isBuy() const { return is_buy_; }
    Quantity getQuantity() const { return quantity_; }
    Quantity getRemainingQuantity() const { return remaining_qty_; }
    Price getPrice() const { return price_; }
    
    void fillQuantity(Quantity filled) {
        if (filled > remaining_qty_) {
            remaining_qty_ = 0;
        } else {
            remaining_qty_ -= filled;
        }
    }
    
    bool isFullyFilled() const { return remaining_qty_ == 0; }

private:
    OrderId id_;
    std::string symbol_;
    bool is_buy_;
    Quantity quantity_;
    Quantity remaining_qty_;
    Price price_;
};

// Simple Trade struct
struct Trade {
    Order::OrderId buy_order_id;
    Order::OrderId sell_order_id;
    Order::Price price;
    Order::Quantity quantity;
    std::string symbol;
};

// Simple OrderBook class
class OrderBook {
public:
    explicit OrderBook(const std::string& symbol) : symbol_(symbol) {}

    std::vector<Trade> addOrder(std::shared_ptr<Order> order) {
        std::vector<Trade> trades;
        
        if (order->isBuy()) {
            // Try to match with sell orders
            auto it = sell_orders_.begin();
            while (it != sell_orders_.end() && !order->isFullyFilled()) {
                if (it->first <= order->getPrice()) {
                    auto& sell_queue = it->second;
                    while (!sell_queue.empty() && !order->isFullyFilled()) {
                        auto sell_order = sell_queue.front();
                        
                        auto trade_qty = std::min(order->getRemainingQuantity(), 
                                                sell_order->getRemainingQuantity());
                        
                        Trade trade;
                        trade.buy_order_id = order->getId();
                        trade.sell_order_id = sell_order->getId();
                        trade.price = sell_order->getPrice();
                        trade.quantity = trade_qty;
                        trade.symbol = symbol_;
                        trades.push_back(trade);
                        
                        order->fillQuantity(trade_qty);
                        sell_order->fillQuantity(trade_qty);
                        
                        if (sell_order->isFullyFilled()) {
                            sell_queue.pop();
                        }
                    }
                    
                    if (sell_queue.empty()) {
                        it = sell_orders_.erase(it);
                    } else {
                        ++it;
                    }
                } else {
                    break;
                }
            }
            
            // Add remaining quantity to buy book
            if (!order->isFullyFilled()) {
                buy_orders_[order->getPrice()].push(order);
            }
        } else {
            // Try to match with buy orders
            auto it = buy_orders_.begin();
            while (it != buy_orders_.end() && !order->isFullyFilled()) {
                if (it->first >= order->getPrice()) {
                    auto& buy_queue = it->second;
                    while (!buy_queue.empty() && !order->isFullyFilled()) {
                        auto buy_order = buy_queue.front();
                        
                        auto trade_qty = std::min(order->getRemainingQuantity(), 
                                                buy_order->getRemainingQuantity());
                        
                        Trade trade;
                        trade.buy_order_id = buy_order->getId();
                        trade.sell_order_id = order->getId();
                        trade.price = buy_order->getPrice();
                        trade.quantity = trade_qty;
                        trade.symbol = symbol_;
                        trades.push_back(trade);
                        
                        order->fillQuantity(trade_qty);
                        buy_order->fillQuantity(trade_qty);
                        
                        if (buy_order->isFullyFilled()) {
                            buy_queue.pop();
                        }
                    }
                    
                    if (buy_queue.empty()) {
                        it = buy_orders_.erase(it);
                    } else {
                        ++it;
                    }
                } else {
                    break;
                }
            }
            
            // Add remaining quantity to sell book
            if (!order->isFullyFilled()) {
                sell_orders_[order->getPrice()].push(order);
            }
        }
        
        return trades;
    }

    Order::Price getBestBid() const {
        return buy_orders_.empty() ? 0 : buy_orders_.begin()->first;
    }

    Order::Price getBestAsk() const {
        return sell_orders_.empty() ? 0 : sell_orders_.begin()->first;
    }

    void printBook(size_t depth = 5) const {
        std::cout << "\n=== Order Book: " << symbol_ << " ===" << std::endl;
        
        std::cout << "\nAsks (Sell Orders):" << std::endl;
        auto ask_it = sell_orders_.rbegin();
        size_t count = 0;
        while (ask_it != sell_orders_.rend() && count < depth) {
            if (!ask_it->second.empty()) {
                Order::Quantity total_qty = 0;
                std::queue<std::shared_ptr<Order>> temp_queue = ask_it->second;
                while (!temp_queue.empty()) {
                    total_qty += temp_queue.front()->getRemainingQuantity();
                    temp_queue.pop();
                }
                
                std::cout << "  $" << std::fixed << std::setprecision(2) 
                         << ask_it->first / 100.0 << " x " << total_qty << std::endl;
                count++;
            }
            ++ask_it;
        }
        
        Order::Price bestBid = getBestBid();
        Order::Price bestAsk = getBestAsk();
        if (bestBid > 0 && bestAsk > 0) {
            std::cout << "\nSpread: $" << std::fixed << std::setprecision(2) 
                     << (bestAsk - bestBid) / 100.0 << std::endl;
        }
        
        std::cout << "\nBids (Buy Orders):" << std::endl;
        auto bid_it = buy_orders_.begin();
        count = 0;
        while (bid_it != buy_orders_.end() && count < depth) {
            if (!bid_it->second.empty()) {
                Order::Quantity total_qty = 0;
                std::queue<std::shared_ptr<Order>> temp_queue = bid_it->second;
                while (!temp_queue.empty()) {
                    total_qty += temp_queue.front()->getRemainingQuantity();
                    temp_queue.pop();
                }
                
                std::cout << "  $" << std::fixed << std::setprecision(2) 
                         << bid_it->first / 100.0 << " x " << total_qty << std::endl;
                count++;
            }
            ++bid_it;
        }
    }

private:
    std::string symbol_;
    std::map<Order::Price, std::queue<std::shared_ptr<Order>>, std::greater<Order::Price>> buy_orders_;  // Descending
    std::map<Order::Price, std::queue<std::shared_ptr<Order>>, std::less<Order::Price>> sell_orders_;     // Ascending
};

// Simple Market Simulator
class MarketSimulator {
private:
    std::mt19937 rng_;
    std::uniform_int_distribution<Order::Price> price_dist_;
    std::uniform_int_distribution<Order::Quantity> qty_dist_;
    std::uniform_int_distribution<int> side_dist_;
    std::atomic<uint64_t> order_counter_;

public:
    MarketSimulator() 
        : rng_(std::random_device{}())
        , price_dist_(10000, 15000)  // $100.00 to $150.00 in cents
        , qty_dist_(100, 10000)
        , side_dist_(0, 1)
        , order_counter_(1) {
    }

    std::shared_ptr<Order> createRandomOrder(const std::string& symbol) {
        Order::OrderId id = order_counter_++;
        bool is_buy = (side_dist_(rng_) == 0);
        Order::Quantity quantity = qty_dist_(rng_);
        Order::Price price = price_dist_(rng_);
        
        return std::make_shared<Order>(id, symbol, is_buy, quantity, price);
    }
};

int main() {
    std::cout << "🚀 HFT Order Matching Engine Demo (Simple Version)" << std::endl;
    std::cout << "=================================================" << std::endl;

    OrderBook book("AAPL");
    MarketSimulator simulator;
    
    std::atomic<uint64_t> trade_count(0);
    std::atomic<uint64_t> order_count(0);

    std::cout << "\nGenerating initial market depth..." << std::endl;
    
    // Generate some initial orders
    for (int i = 0; i < 1000; ++i) {
        auto order = simulator.createRandomOrder("AAPL");
        auto trades = book.addOrder(order);
        
        order_count++;
        trade_count += trades.size();
        
        if (trades.size() > 0 && trade_count % 100 == 0) {
            std::cout << "Executed trade #" << trade_count 
                     << " - AAPL $" << std::fixed << std::setprecision(2) 
                     << trades[0].price / 100.0 << " x " << trades[0].quantity << std::endl;
        }
    }
    
    // Show order book
    book.printBook();
    
    std::cout << "\nRunning high-frequency simulation..." << std::endl;
    auto start_time = std::chrono::steady_clock::now();
    
    // Generate more orders
    const int NUM_ORDERS = 10000;
    for (int i = 0; i < NUM_ORDERS; ++i) {
        auto order = simulator.createRandomOrder("AAPL");
        auto trades = book.addOrder(order);
        
        order_count++;
        trade_count += trades.size();
        
        // Periodic output
        if (i % 1000 == 0) {
            std::cout << "Processed " << order_count << " orders, "
                     << trade_count << " trades executed" << std::endl;
        }
    }
    
    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double>(end_time - start_time).count();
    
    std::cout << "\n=== Final Statistics ===" << std::endl;
    std::cout << "Total Orders: " << order_count << std::endl;
    std::cout << "Total Trades: " << trade_count << std::endl;
    std::cout << "Duration: " << std::fixed << std::setprecision(3) << duration << " seconds" << std::endl;
    std::cout << "Orders/sec: " << std::fixed << std::setprecision(0) << NUM_ORDERS / duration << std::endl;
    std::cout << "Trades/sec: " << std::fixed << std::setprecision(0) << trade_count / duration << std::endl;
    
    // Final order book
    book.printBook();
    
    std::cout << "\n✅ Simulation completed successfully!" << std::endl;
    
    return 0;
}
