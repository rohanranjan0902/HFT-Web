#include "Order.h"
#include "OrderBook.h"
#include "MatchingEngine.h"
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>

using namespace HFT;

void testBasicOrderCreation() {
    std::cout << "Testing basic order creation..." << std::endl;
    
    auto order = std::make_shared<Order>(1, "AAPL", Side::BUY, OrderType::LIMIT, 100, 15000);
    
    assert(order->getId() == 1);
    assert(order->getSymbol() == "AAPL");
    assert(order->getSide() == Side::BUY);
    assert(order->getType() == OrderType::LIMIT);
    assert(order->getQuantity() == 100);
    assert(order->getRemainingQuantity() == 100);
    assert(order->getPrice() == 15000);
    assert(!order->isFullyFilled());
    
    order->fillQuantity(50);
    assert(order->getRemainingQuantity() == 50);
    assert(!order->isFullyFilled());
    
    order->fillQuantity(50);
    assert(order->getRemainingQuantity() == 0);
    assert(order->isFullyFilled());
    
    std::cout << "✅ Basic order creation test passed" << std::endl;
}

void testOrderBookOperations() {
    std::cout << "Testing order book operations..." << std::endl;
    
    OrderBook book("TESTSY");
    
    // Test empty book
    assert(book.getBestBid() == 0);
    assert(book.getBestAsk() == 0);
    assert(book.getTotalBidLevels() == 0);
    assert(book.getTotalAskLevels() == 0);
    
    // Add some orders
    auto buy_order = std::make_shared<Order>(1, "TESTSY", Side::BUY, OrderType::LIMIT, 100, 10000);
    auto sell_order = std::make_shared<Order>(2, "TESTSY", Side::SELL, OrderType::LIMIT, 100, 10100);
    
    auto trades1 = book.addOrder(buy_order);
    assert(trades1.empty()); // No matching order yet
    
    auto trades2 = book.addOrder(sell_order);
    assert(trades2.empty()); // Prices don't cross
    
    // Verify book state
    assert(book.getBestBid() == 10000);
    assert(book.getBestAsk() == 10100);
    assert(book.getTotalBidLevels() == 1);
    assert(book.getTotalAskLevels() == 1);
    
    // Add crossing order
    auto market_buy = std::make_shared<Order>(3, "TESTSY", Side::BUY, OrderType::MARKET, 50, 0);
    auto trades3 = book.addOrder(market_buy);
    
    assert(trades3.size() == 1);
    assert(trades3[0].quantity == 50);
    assert(trades3[0].price == 10100);
    
    std::cout << "✅ Order book operations test passed" << std::endl;
}

void testMatchingEngine() {
    std::cout << "Testing matching engine..." << std::endl;
    
    MatchingEngine engine(1);
    engine.start();
    
    std::atomic<int> trade_count{0};
    engine.setTradeCallback([&trade_count](const Trade& trade) {
        trade_count++;
    });
    
    // Add some orders
    auto buy_order = std::make_shared<Order>(1, "AAPL", Side::BUY, OrderType::LIMIT, 100, 15000);
    auto sell_order = std::make_shared<Order>(2, "AAPL", Side::SELL, OrderType::LIMIT, 100, 15000);
    
    assert(engine.submitOrder(buy_order));
    assert(engine.submitOrder(sell_order));
    
    // Wait for processing
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    assert(trade_count.load() == 1);
    
    engine.stop();
    
    std::cout << "✅ Matching engine test passed" << std::endl;
}

void testPerformanceBasics() {
    std::cout << "Testing basic performance..." << std::endl;
    
    MatchingEngine engine(2);
    engine.start();
    
    const int NUM_ORDERS = 1000;
    auto start = std::chrono::steady_clock::now();
    
    for (int i = 0; i < NUM_ORDERS; ++i) {
        Side side = (i % 2 == 0) ? Side::BUY : Side::SELL;
        auto order = std::make_shared<Order>(i, "PERF", side, OrderType::LIMIT, 100, 10000 + (i % 100));
        engine.submitOrder(order);
    }
    
    // Wait for processing
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    auto stats = engine.getStats();
    assert(stats.total_orders_processed > 0);
    
    std::cout << "  Processed " << stats.total_orders_processed << " orders" << std::endl;
    std::cout << "  Average latency: " << stats.avg_latency_ns / 1000.0 << " μs" << std::endl;
    
    engine.stop();
    
    std::cout << "✅ Basic performance test passed" << std::endl;
}

int main() {
    std::cout << "🧪 Running HFT Order Matching Engine Tests" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    try {
        testBasicOrderCreation();
        testOrderBookOperations();
        testMatchingEngine();
        testPerformanceBasics();
        
        std::cout << "\n✅ All tests passed successfully!" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cout << "\n❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cout << "\n❌ Test failed with unknown exception" << std::endl;
        return 1;
    }
}
