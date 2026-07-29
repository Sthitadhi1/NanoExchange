#ifndef NANOEXCHANGE_STATISTICS_H
#define NANOEXCHANGE_STATISTICS_H

#include <cstdint>
#include <vector>
#include <string>
#include <mutex>
#include <chrono>

namespace NanoExchange {

struct LatencyStats {
    double minNs{0.0};
    double maxNs{0.0};
    double meanNs{0.0};
    double medianNs{0.0}; // P50
    double p90Ns{0.0};
    double p99Ns{0.0};

    double minUs() const { return minNs / 1000.0; }
    double maxUs() const { return maxNs / 1000.0; }
    double meanUs() const { return meanNs / 1000.0; }
    double medianUs() const { return medianNs / 1000.0; }
    double p90Us() const { return p90Ns / 1000.0; }
    double p99Us() const { return p99Ns / 1000.0; }
};

struct ExchangeMetrics {
    uint64_t totalOrdersProcessed{0};
    uint64_t totalTradesExecuted{0};
    uint64_t totalVolumeTraded{0};
    double totalValueTraded{0.0};
    double durationSeconds{0.0};
    double ordersPerSecond{0.0};
    LatencyStats latencyStats;
};

class StatisticsEngine {
private:
    std::vector<double> latenciesNs_;
    uint64_t totalOrdersProcessed_{0};
    uint64_t totalTradesExecuted_{0};
    uint64_t totalVolumeTraded_{0};
    double totalValueTraded_{0.0};
    
    std::chrono::high_resolution_clock::time_point startTime_;
    std::chrono::high_resolution_clock::time_point endTime_;
    bool isRunning_{false};
    mutable std::mutex statsMutex_;

public:
    StatisticsEngine();
    ~StatisticsEngine() = default;

    void startBenchmark();
    void stopBenchmark();
    void reset();

    void recordLatency(double durationNanoseconds);
    void recordTrade(uint64_t quantity, double price);
    void incrementOrderCount(uint64_t count = 1);

    ExchangeMetrics calculateMetrics() const;
    void printReport() const;
    bool exportToCSV(const std::string& filepath) const;
};

} // namespace NanoExchange

#endif // NANOEXCHANGE_STATISTICS_H
