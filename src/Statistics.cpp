#include "Statistics.h"
#include <algorithm>
#include <numeric>
#include <iostream>
#include <fstream>
#include <iomanip>

namespace NanoExchange {

StatisticsEngine::StatisticsEngine() {
    reset();
}

void StatisticsEngine::reset() {
    std::lock_guard<std::mutex> lock(statsMutex_);
    latenciesNs_.clear();
    totalOrdersProcessed_ = 0;
    totalTradesExecuted_ = 0;
    totalVolumeTraded_ = 0;
    totalValueTraded_ = 0.0;
    isRunning_ = false;
}

void StatisticsEngine::startBenchmark() {
    std::lock_guard<std::mutex> lock(statsMutex_);
    latenciesNs_.clear();
    totalOrdersProcessed_ = 0;
    totalTradesExecuted_ = 0;
    totalVolumeTraded_ = 0;
    totalValueTraded_ = 0.0;
    startTime_ = std::chrono::high_resolution_clock::now();
    isRunning_ = true;
}

void StatisticsEngine::stopBenchmark() {
    std::lock_guard<std::mutex> lock(statsMutex_);
    endTime_ = std::chrono::high_resolution_clock::now();
    isRunning_ = false;
}

void StatisticsEngine::recordLatency(double durationNanoseconds) {
    std::lock_guard<std::mutex> lock(statsMutex_);
    latenciesNs_.push_back(durationNanoseconds);
    totalOrdersProcessed_++;
}

void StatisticsEngine::recordTrade(uint64_t quantity, double price) {
    std::lock_guard<std::mutex> lock(statsMutex_);
    totalTradesExecuted_++;
    totalVolumeTraded_ += quantity;
    totalValueTraded_ += (price * quantity);
}

void StatisticsEngine::incrementOrderCount(uint64_t count) {
    std::lock_guard<std::mutex> lock(statsMutex_);
    totalOrdersProcessed_ += count;
}

ExchangeMetrics StatisticsEngine::calculateMetrics() const {
    std::lock_guard<std::mutex> lock(statsMutex_);

    ExchangeMetrics metrics;
    metrics.totalOrdersProcessed = totalOrdersProcessed_;
    metrics.totalTradesExecuted = totalTradesExecuted_;
    metrics.totalVolumeTraded = totalVolumeTraded_;
    metrics.totalValueTraded = totalValueTraded_;

    auto now = isRunning_ ? std::chrono::high_resolution_clock::now() : endTime_;
    std::chrono::duration<double> elapsed = now - startTime_;
    metrics.durationSeconds = elapsed.count() > 0.0 ? elapsed.count() : 0.000001;
    metrics.ordersPerSecond = static_cast<double>(metrics.totalOrdersProcessed) / metrics.durationSeconds;

    if (latenciesNs_.empty()) {
        return metrics;
    }

    std::vector<double> sorted = latenciesNs_;
    std::sort(sorted.begin(), sorted.end());

    size_t n = sorted.size();
    metrics.latencyStats.minNs = sorted.front();
    metrics.latencyStats.maxNs = sorted.back();

    double sum = std::accumulate(sorted.begin(), sorted.end(), 0.0);
    metrics.latencyStats.meanNs = sum / n;

    metrics.latencyStats.medianNs = sorted[n / 2];
    metrics.latencyStats.p90Ns = sorted[static_cast<size_t>(n * 0.90)];
    metrics.latencyStats.p99Ns = sorted[static_cast<size_t>(n * 0.99)];

    return metrics;
}

void StatisticsEngine::printReport() const {
    ExchangeMetrics m = calculateMetrics();

    std::cout << "\n===================================================\n";
    std::cout << "         NANOEXCHANGE STATISTICS & METRICS         \n";
    std::cout << "===================================================\n";
    std::cout << "  Orders Processed  : " << m.totalOrdersProcessed << "\n";
    std::cout << "  Trades Executed   : " << m.totalTradesExecuted << "\n";
    std::cout << "  Total Volume      : " << m.totalVolumeTraded << " shares\n";
    std::cout << "  Total Value       : $" << std::fixed << std::setprecision(2) << m.totalValueTraded << "\n";
    std::cout << "  Duration          : " << std::setprecision(4) << m.durationSeconds << " seconds\n";
    std::cout << "  Throughput        : " << std::setprecision(2) << m.ordersPerSecond << " orders/sec\n";
    std::cout << "  -------------------------------------------------\n";
    std::cout << "  LATENCY PROFILE (per order):\n";
    std::cout << "    Min Latency     : " << std::setprecision(3) << m.latencyStats.minUs() << " µs (" << m.latencyStats.minNs << " ns)\n";
    std::cout << "    Mean Latency    : " << m.latencyStats.meanUs() << " µs (" << m.latencyStats.meanNs << " ns)\n";
    std::cout << "    P50 (Median)    : " << m.latencyStats.medianUs() << " µs (" << m.latencyStats.medianNs << " ns)\n";
    std::cout << "    P90 Latency     : " << m.latencyStats.p90Us() << " µs (" << m.latencyStats.p90Ns << " ns)\n";
    std::cout << "    P99 Latency     : " << m.latencyStats.p99Us() << " µs (" << m.latencyStats.p99Ns << " ns)\n";
    std::cout << "    Max Latency     : " << m.latencyStats.maxUs() << " µs (" << m.latencyStats.maxNs << " ns)\n";
    std::cout << "===================================================\n\n";
}

bool StatisticsEngine::exportToCSV(const std::string& filepath) const {
    ExchangeMetrics m = calculateMetrics();
    std::ofstream csv(filepath, std::ios::out);
    if (!csv.is_open()) {
        return false;
    }

    csv << "Metric,Value,Unit\n";
    csv << "TotalOrdersProcessed," << m.totalOrdersProcessed << ",count\n";
    csv << "TotalTradesExecuted," << m.totalTradesExecuted << ",count\n";
    csv << "TotalVolumeTraded," << m.totalVolumeTraded << ",shares\n";
    csv << "TotalValueTraded," << std::fixed << std::setprecision(2) << m.totalValueTraded << ",USD\n";
    csv << "DurationSeconds," << std::setprecision(6) << m.durationSeconds << ",seconds\n";
    csv << "Throughput," << std::setprecision(2) << m.ordersPerSecond << ",orders_per_sec\n";
    csv << "MinLatencyUs," << std::setprecision(4) << m.latencyStats.minUs() << ",us\n";
    csv << "MeanLatencyUs," << m.latencyStats.meanUs() << ",us\n";
    csv << "P50LatencyUs," << m.latencyStats.medianUs() << ",us\n";
    csv << "P90LatencyUs," << m.latencyStats.p90Us() << ",us\n";
    csv << "P99LatencyUs," << m.latencyStats.p99Us() << ",us\n";
    csv << "MaxLatencyUs," << m.latencyStats.maxUs() << ",us\n";

    csv.close();
    return true;
}

} // namespace NanoExchange
