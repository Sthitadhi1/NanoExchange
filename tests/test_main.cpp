#include "Order.h"
#include "Trade.h"
#include "ExecutionReport.h"
#include "MemoryPool.h"
#include "OrderBook.h"
#include "MatchingEngine.h"
#include "OrderManager.h"
#include "Statistics.h"
#include "Logger.h"
#include <iostream>
#include <cassert>
#include <vector>
#include <cmath>

using namespace NanoExchange;

#define TEST_ASSERT(condition, msg) \
    do { \
        if (!(condition)) { \
            std::cerr << "  [FAIL] " << msg << " (" << __FILE__ << ":" << __LINE__ << ")\n"; \
            failedTests++; \
            return; \
        } \
    } while (0)

#define RUN_TEST(testFunc) \
    do { \
        std::cout << "[RUNNING] " << #testFunc << " ... "; \
        int currentFails = failedTests; \
        testFunc(); \
        if (failedTests == currentFails) { \
            std::cout << "PASSED\n"; \
            passedTests++; \
        } \
    } while (0)

static int passedTests = 0;
static int failedTests = 0;

void testOrderBasics() {
    Order o(101, 1, Side::BUY, OrderType::LIMIT, 150.50, 100);
    TEST_ASSERT(o.orderId == 101, "OrderId should be 101");
    TEST_ASSERT(o.traderId == 1, "TraderId should be 1");
    TEST_ASSERT(o.side == Side::BUY, "Side should be BUY");
    TEST_ASSERT(o.price == 150.50, "Price should be 150.50");
    TEST_ASSERT(o.quantity == 100, "Quantity should be 100");
    TEST_ASSERT(o.getRemainingQuantity() == 100, "Remaining quantity should be 100");
    TEST_ASSERT(!o.isFilled(), "Order should not be filled initially");

    o.filledQuantity = 40;
    TEST_ASSERT(o.getRemainingQuantity() == 60, "Remaining quantity should be 60");
    TEST_ASSERT(!o.isFilled(), "Order should not be filled when partially filled");

    o.filledQuantity = 100;
    TEST_ASSERT(o.getRemainingQuantity() == 0, "Remaining quantity should be 0");
    TEST_ASSERT(o.isFilled(), "Order should be filled when filledQuantity == quantity");
}

void testMemoryPool() {
    MemoryPool<Order, 64> pool;
    TEST_ASSERT(pool.activeAllocations() == 0, "Pool active allocations should be 0");

    Order* o1 = pool.allocate(1, 10, Side::BUY, OrderType::LIMIT, 100.0, 50);
    Order* o2 = pool.allocate(2, 10, Side::SELL, OrderType::LIMIT, 105.0, 30);
    TEST_ASSERT(pool.activeAllocations() == 2, "Active allocations should be 2");

    pool.deallocate(o1);
    TEST_ASSERT(pool.activeAllocations() == 1, "Active allocations should be 1 after single deallocate");

    pool.deallocate(o2);
    TEST_ASSERT(pool.activeAllocations() == 0, "Active allocations should be 0 after all deallocated");
}

void testOrderBookPriorityAndLookup() {
    MemoryPool<Order> pool;
    OrderBook book(pool);

    Order* b1 = pool.allocate(1, 10, Side::BUY, OrderType::LIMIT, 100.0, 50);
    Order* b2 = pool.allocate(2, 11, Side::BUY, OrderType::LIMIT, 102.0, 30); // Higher price -> Top bid
    Order* b3 = pool.allocate(3, 12, Side::BUY, OrderType::LIMIT, 100.0, 40); // Same price as b1 -> Time priority behind b1

    Order* a1 = pool.allocate(4, 20, Side::SELL, OrderType::LIMIT, 105.0, 60);
    Order* a2 = pool.allocate(5, 21, Side::SELL, OrderType::LIMIT, 103.0, 20); // Lower price -> Top ask

    book.addOrder(b1);
    book.addOrder(b2);
    book.addOrder(b3);
    book.addOrder(a1);
    book.addOrder(a2);

    TEST_ASSERT(book.getBestBid() == 102.0, "Best bid should be 102.0");
    TEST_ASSERT(book.getBestAsk() == 103.0, "Best ask should be 103.0");
    TEST_ASSERT(std::abs(book.getSpread() - 1.0) < 0.0001, "Spread should be 1.0");

    TEST_ASSERT(book.findOrder(2) == b2, "O(1) Order lookup for ID 2 should return b2");

    // Cancel Best Bid (b2)
    Order* cancelled = nullptr;
    TEST_ASSERT(book.cancelOrder(2, cancelled), "Cancelling order 2 should succeed");
    TEST_ASSERT(cancelled == b2, "Cancelled pointer should match b2");
    TEST_ASSERT(book.getBestBid() == 100.0, "Best bid after cancel should be 100.0");
    TEST_ASSERT(book.getBestBidVolume() == 90, "Volume at 100.0 should be 50 + 40 = 90");
}

void testMatchingEngineLimitOrders() {
    MatchingEngine engine;
    OrderManager om(engine);

    // Place passive sell order: 100 shares @ $100.00
    ExecutionReport r1 = om.placeLimitOrder(1, Side::SELL, 100.0, 100);
    TEST_ASSERT(r1.reportType == ReportType::ACCEPTED, "Maker order should be accepted");

    // Place crossing buy order: 60 shares @ $100.00
    ExecutionReport r2 = om.placeLimitOrder(2, Side::BUY, 100.0, 60);
    TEST_ASSERT(r2.reportType == ReportType::FILLED, "Taker buy order should be completely filled");
    TEST_ASSERT(r2.filledQuantity == 60, "Taker filled quantity should be 60");

    TEST_ASSERT(engine.getTradeCount() == 1, "Should have generated 1 trade");
    Trade trade = engine.getTradeHistory()[0];
    TEST_ASSERT(trade.quantity == 60, "Trade quantity should be 60");
    TEST_ASSERT(trade.price == 100.0, "Trade price should be 100.0");

    // Best ask should still have 40 shares @ $100.00 remaining
    TEST_ASSERT(engine.getOrderBook().getBestAsk() == 100.0, "Best ask should remain 100.0");
    TEST_ASSERT(engine.getOrderBook().getBestAskVolume() == 40, "Best ask volume should be 40");
}

void testMarketOrderExecution() {
    MatchingEngine engine;
    OrderManager om(engine);

    om.placeLimitOrder(1, Side::SELL, 100.0, 50);
    om.placeLimitOrder(2, Side::SELL, 101.0, 50);

    ExecutionReport r = om.placeMarketOrder(3, Side::BUY, 70);
    TEST_ASSERT(r.reportType == ReportType::FILLED, "Market buy order should be filled");
    TEST_ASSERT(engine.getTradeCount() == 2, "Market order crossing 2 price levels should generate 2 trades");

    TEST_ASSERT(engine.getOrderBook().getBestAsk() == 101.0, "Best ask should now be 101.0");
    TEST_ASSERT(engine.getOrderBook().getBestAskVolume() == 30, "Remaining volume at 101.0 should be 30");
}

void testIOCOrderExecution() {
    MatchingEngine engine;
    OrderManager om(engine);

    om.placeLimitOrder(1, Side::SELL, 100.0, 40);

    // Submit IOC Buy for 100 shares @ $100.00 -> should fill 40, cancel remaining 60
    ExecutionReport r = om.placeIOCOrder(2, Side::BUY, 100.0, 100);
    TEST_ASSERT(r.reportType == ReportType::CANCELLED, "IOC order with partial fill should return CANCELLED status for remaining portion");
    TEST_ASSERT(engine.getOrderBook().totalOrders() == 0, "No order should remain in order book");
    TEST_ASSERT(engine.getTradeCount() == 1, "1 trade for 40 shares should be generated");
}

void testFOKOrderExecution() {
    MatchingEngine engine;
    OrderManager om(engine);

    om.placeLimitOrder(1, Side::SELL, 100.0, 40);

    // FOK Buy for 50 shares @ $100.00 -> insufficient liquidity (only 40 available) -> REJECTED
    ExecutionReport r1 = om.placeFOKOrder(2, Side::BUY, 100.0, 50);
    TEST_ASSERT(r1.reportType == ReportType::REJECTED, "FOK order should be rejected when insufficient liquidity");
    TEST_ASSERT(engine.getTradeCount() == 0, "0 trades should be generated for rejected FOK");

    // FOK Buy for 40 shares @ $100.00 -> sufficient liquidity -> FILLED
    ExecutionReport r2 = om.placeFOKOrder(3, Side::BUY, 100.0, 40);
    TEST_ASSERT(r2.reportType == ReportType::FILLED, "FOK order should be filled when liquidity is sufficient");
    TEST_ASSERT(engine.getTradeCount() == 1, "1 trade should be generated for filled FOK");
}

void testOrderModify() {
    MatchingEngine engine;
    OrderManager om(engine);

    ExecutionReport r1 = om.placeLimitOrder(1, Side::BUY, 100.0, 50);
    OrderID id = r1.orderId;

    // Modify quantity down from 50 to 30 at same price -> keep priority
    bool mod1 = om.modifyOrder(id, 100.0, 30);
    TEST_ASSERT(mod1, "Modifying quantity down should succeed");
    TEST_ASSERT(engine.getOrderBook().getBestBidVolume() == 30, "Best bid volume should be updated to 30");

    // Modify price up from 100.0 to 102.0 -> reset priority & price update
    bool mod2 = om.modifyOrder(id, 102.0, 30);
    TEST_ASSERT(mod2, "Modifying price up should succeed");
    TEST_ASSERT(engine.getOrderBook().getBestBid() == 102.0, "Best bid price should be updated to 102.0");
}

void testStatisticsEngine() {
    StatisticsEngine stats;
    stats.startBenchmark();
    stats.recordLatency(120.0);
    stats.recordLatency(80.0);
    stats.recordLatency(300.0);
    stats.recordTrade(50, 100.0);
    stats.stopBenchmark();

    ExchangeMetrics m = stats.calculateMetrics();
    TEST_ASSERT(m.totalOrdersProcessed == 3, "Total orders processed should be 3");
    TEST_ASSERT(m.totalTradesExecuted == 1, "Total trades executed should be 1");
    TEST_ASSERT(m.totalVolumeTraded == 50, "Total volume should be 50");
    TEST_ASSERT(m.totalValueTraded == 5000.0, "Total value should be 5000.0");
    TEST_ASSERT(m.latencyStats.minNs == 80.0, "Min latency should be 80.0 ns");
    TEST_ASSERT(m.latencyStats.maxNs == 300.0, "Max latency should be 300.0 ns");

    TEST_ASSERT(stats.exportToCSV("test_stats.csv"), "Exporting stats to CSV should succeed");
}

int main() {
    Logger::getInstance().setLogLevel(LogLevel::OFF); // Quiet logger for unit test runner

    std::cout << "===================================================\n";
    std::cout << "         NANOEXCHANGE UNIT TEST SUITE             \n";
    std::cout << "===================================================\n";

    RUN_TEST(testOrderBasics);
    RUN_TEST(testMemoryPool);
    RUN_TEST(testOrderBookPriorityAndLookup);
    RUN_TEST(testMatchingEngineLimitOrders);
    RUN_TEST(testMarketOrderExecution);
    RUN_TEST(testIOCOrderExecution);
    RUN_TEST(testFOKOrderExecution);
    RUN_TEST(testOrderModify);
    RUN_TEST(testStatisticsEngine);

    std::cout << "===================================================\n";
    std::cout << " SUMMARY: " << passedTests << " Passed, " << failedTests << " Failed.\n";
    std::cout << "===================================================\n";

    return (failedTests == 0) ? 0 : 1;
}
