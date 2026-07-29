#include "MarketSimulator.h"
#include "Logger.h"
#include <chrono>
#include <cmath>
#include <algorithm>

namespace NanoExchange {

void MarketSimulator::runSimulation() {
    LOG_INFO("MarketSimulator: Starting simulation with " + std::to_string(config_.totalOrders) + " total orders across " + std::to_string(config_.numThreads) + " thread(s)...");
    ordersGenerated_.store(0);
    statsEngine_.startBenchmark();

    size_t ordersPerThread = config_.totalOrders / config_.numThreads;
    std::vector<std::thread> threads;
    threads.reserve(config_.numThreads);

    for (size_t i = 0; i < config_.numThreads; ++i) {
        threads.emplace_back(&MarketSimulator::workerTask, this, i, ordersPerThread);
    }

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    statsEngine_.stopBenchmark();
    LOG_INFO("MarketSimulator: Simulation completed successfully.");
}

void MarketSimulator::runBurstSimulation(size_t burstSize) {
    LOG_INFO("MarketSimulator: Starting burst simulation with " + std::to_string(burstSize) + " orders...");
    SimulatorConfig tempConfig = config_;
    tempConfig.totalOrders = burstSize;
    tempConfig.numThreads = 1;
    
    SimulatorConfig oldConfig = config_;
    config_ = tempConfig;

    runSimulation();

    config_ = oldConfig;
}

void MarketSimulator::workerTask(size_t threadId, size_t ordersPerThread) {
    std::mt19937_64 rng(std::random_device{}() + threadId * 1000);

    std::uniform_int_distribution<uint32_t> traderDist(1, config_.numTraders);
    std::uniform_int_distribution<uint32_t> sideDist(0, 1);
    std::uniform_int_distribution<uint32_t> actionDist(1, 100);
    std::uniform_int_distribution<uint32_t> qtyDist(config_.minQuantity, config_.maxQuantity);
    std::normal_distribution<double> priceDist(config_.initialPrice, config_.volatility);

    double currentRefPrice = config_.initialPrice;
    std::vector<OrderID> activeOrders;
    activeOrders.reserve(1000);

    for (size_t i = 0; i < ordersPerThread; ++i) {
        TraderID traderId = traderDist(rng);
        Side side = (sideDist(rng) == 0) ? Side::BUY : Side::SELL;
        Quantity qty = qtyDist(rng);
        uint32_t actionVal = actionDist(rng);

        // Price random walk step
        currentRefPrice += priceDist(rng) - config_.initialPrice;
        currentRefPrice = std::max(1.0, currentRefPrice);
        
        // Round price to tick size
        Price price = std::round(currentRefPrice / config_.minTickSize) * config_.minTickSize;

        auto t0 = std::chrono::high_resolution_clock::now();

        if (actionVal <= config_.limitOrderPct) {
            // Submit Limit Order
            ExecutionReport report = orderManager_.placeLimitOrder(traderId, side, price, qty);
            if (report.reportType == ReportType::ACCEPTED || report.reportType == ReportType::PARTIALLY_FILLED) {
                activeOrders.push_back(report.orderId);
            }
        } else if (actionVal <= config_.limitOrderPct + config_.marketOrderPct) {
            // Submit Market Order
            orderManager_.placeMarketOrder(traderId, side, qty);
        } else if (actionVal <= config_.limitOrderPct + config_.marketOrderPct + config_.cancelOrderPct) {
            // Cancel Order
            if (!activeOrders.empty()) {
                std::uniform_int_distribution<size_t> cancelIdxDist(0, activeOrders.size() - 1);
                size_t idx = cancelIdxDist(rng);
                OrderID idToCancel = activeOrders[idx];

                orderManager_.cancelOrder(idToCancel);
                
                // Swap and pop
                activeOrders[idx] = activeOrders.back();
                activeOrders.pop_back();
            }
        } else {
            // Modify Order
            if (!activeOrders.empty()) {
                std::uniform_int_distribution<size_t> modIdxDist(0, activeOrders.size() - 1);
                size_t idx = modIdxDist(rng);
                OrderID idToMod = activeOrders[idx];

                Price newPrice = std::round((price + (side == Side::BUY ? 0.05 : -0.05)) / config_.minTickSize) * config_.minTickSize;
                newPrice = std::max(0.01, newPrice);
                Quantity newQty = qtyDist(rng);

                orderManager_.modifyOrder(idToMod, newPrice, newQty);
            }
        }

        auto t1 = std::chrono::high_resolution_clock::now();
        double durationNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
        
        statsEngine_.recordLatency(durationNs);
        ordersGenerated_++;
    }
}

} // namespace NanoExchange
