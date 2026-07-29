#ifndef NANOEXCHANGE_MARKETSIMULATOR_H
#define NANOEXCHANGE_MARKETSIMULATOR_H

#include "OrderManager.h"
#include "Statistics.h"
#include <random>
#include <atomic>
#include <thread>
#include <vector>

namespace NanoExchange {

struct SimulatorConfig {
    size_t totalOrders{100000};
    size_t numTraders{10};
    double initialPrice{100.0};
    double volatility{0.05};       // Price random walk standard deviation
    double minTickSize{0.01};
    uint32_t minQuantity{10};
    uint32_t maxQuantity{500};

    // Order type probability weights (sum = 100)
    uint32_t limitOrderPct{70};
    uint32_t marketOrderPct{15};
    uint32_t cancelOrderPct{10};
    uint32_t modifyOrderPct{5};

    size_t numThreads{1};
};

class MarketSimulator {
private:
    OrderManager& orderManager_;
    StatisticsEngine& statsEngine_;
    SimulatorConfig config_;

    std::atomic<bool> isRunning_{false};
    std::atomic<size_t> ordersGenerated_{0};

    void workerTask(size_t threadId, size_t ordersPerThread);

public:
    MarketSimulator(OrderManager& om, StatisticsEngine& stats, SimulatorConfig config = {})
        : orderManager_(om), statsEngine_(stats), config_(config) {}

    void setConfig(const SimulatorConfig& config) { config_ = config; }
    const SimulatorConfig& getConfig() const { return config_; }

    void runSimulation();
    void runBurstSimulation(size_t burstSize = 10000);
    
    size_t getOrdersGenerated() const { return ordersGenerated_.load(); }
};

} // namespace NanoExchange

#endif // NANOEXCHANGE_MARKETSIMULATOR_H
