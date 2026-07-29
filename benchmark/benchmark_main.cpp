#include "OrderManager.h"
#include "MatchingEngine.h"
#include "MarketSimulator.h"
#include "Statistics.h"
#include "Logger.h"
#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>

using namespace NanoExchange;

void runOrderInsertionBenchmark(size_t numOrders = 500000) {
    std::cout << "\n---------------------------------------------------\n";
    std::cout << " BENCHMARK 1: Non-Crossing Limit Order Insertion   \n";
    std::cout << " Iterations: " << numOrders << " orders\n";
    std::cout << "---------------------------------------------------\n";

    MatchingEngine engine(numOrders + 100, false);
    OrderManager om(engine);
    StatisticsEngine stats;

    stats.startBenchmark();

    // Alternate Bids at 99.00 and Asks at 101.00 (non-crossing)
    for (size_t i = 1; i <= numOrders; ++i) {
        Side side = (i % 2 == 0) ? Side::BUY : Side::SELL;
        Price price = (side == Side::BUY) ? 99.0 : 101.0;

        auto t0 = std::chrono::high_resolution_clock::now();
        om.placeLimitOrder(static_cast<TraderID>(i % 100 + 1), side, price, 100);
        auto t1 = std::chrono::high_resolution_clock::now();

        double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
        stats.recordLatency(durNs);
    }

    stats.stopBenchmark();
    stats.printReport();
}

void runMatchingEngineBenchmark(size_t numOrders = 500000) {
    std::cout << "\n---------------------------------------------------\n";
    std::cout << " BENCHMARK 2: Crossing Orders (Full Execution)    \n";
    std::cout << " Iterations: " << numOrders << " orders\n";
    std::cout << "---------------------------------------------------\n";

    MatchingEngine engine(numOrders + 100, false);
    OrderManager om(engine);
    StatisticsEngine stats;

    engine.setTradeCallback([&stats](const Trade& trade) {
        stats.recordTrade(trade.quantity, trade.price);
    });

    stats.startBenchmark();

    // Pre-populate ask side with 250,000 limit orders @ $100.00
    size_t half = numOrders / 2;
    for (size_t i = 1; i <= half; ++i) {
        om.placeLimitOrder(1, Side::SELL, 100.0, 100);
    }

    // Submit 250,000 crossing buy orders @ $100.00
    for (size_t i = 1; i <= half; ++i) {
        auto t0 = std::chrono::high_resolution_clock::now();
        om.placeLimitOrder(2, Side::BUY, 100.0, 100);
        auto t1 = std::chrono::high_resolution_clock::now();

        double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
        stats.recordLatency(durNs);
    }

    stats.stopBenchmark();
    stats.printReport();
}

void runOrderCancellationBenchmark(size_t numOrders = 250000) {
    std::cout << "\n---------------------------------------------------\n";
    std::cout << " BENCHMARK 3: O(1) Order Cancellation Speed      \n";
    std::cout << " Iterations: " << numOrders << " cancels\n";
    std::cout << "---------------------------------------------------\n";

    MatchingEngine engine(numOrders + 100, false);
    OrderManager om(engine);
    StatisticsEngine stats;

    std::vector<OrderID> ids;
    ids.reserve(numOrders);

    // Insert orders
    for (size_t i = 1; i <= numOrders; ++i) {
        ExecutionReport r = om.placeLimitOrder(1, Side::BUY, 100.0 + (i % 50) * 0.1, 50);
        ids.push_back(r.orderId);
    }

    stats.startBenchmark();

    // Cancel all inserted orders
    for (OrderID id : ids) {
        auto t0 = std::chrono::high_resolution_clock::now();
        om.cancelOrder(id);
        auto t1 = std::chrono::high_resolution_clock::now();

        double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
        stats.recordLatency(durNs);
    }

    stats.stopBenchmark();
    stats.printReport();
}

int main() {
    Logger::getInstance().setLogLevel(LogLevel::OFF);

    std::cout << "===================================================\n";
    std::cout << "        NANOEXCHANGE HIGH PERFORMANCE BENCHMARK    \n";
    std::cout << "===================================================\n";

    runOrderInsertionBenchmark(500000);
    runMatchingEngineBenchmark(500000);
    runOrderCancellationBenchmark(250000);

    return 0;
}
