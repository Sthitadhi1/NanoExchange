#ifndef NANOEXCHANGE_MATCHINGENGINE_H
#define NANOEXCHANGE_MATCHINGENGINE_H

#include "Order.h"
#include "Trade.h"
#include "ExecutionReport.h"
#include "OrderBook.h"
#include "MemoryPool.h"
#include <vector>
#include <functional>
#include <mutex>
#include <atomic>

namespace NanoExchange {

using TradeCallback = std::function<void(const Trade&)>;
using ExecutionReportCallback = std::function<void(const ExecutionReport&)>;

class MatchingEngine {
private:
    MemoryPool<Order> memoryPool_;
    OrderBook orderBook_;
    std::atomic<TradeID> nextTradeId_{1};
    
    std::vector<Trade> tradeHistory_;
    std::vector<ExecutionReport> reportHistory_;

    TradeCallback tradeCallback_{nullptr};
    ExecutionReportCallback reportCallback_{nullptr};

    mutable std::mutex engineMutex_;
    bool recordHistory_{true};

    void processBuyOrder(Order* incomingOrder);
    void processSellOrder(Order* incomingOrder);
    bool checkFOKAvailable(const Order* order) const;
    
    void emitTrade(OrderID buyId, OrderID sellId, TraderID buyer, TraderID seller, Price price, Quantity qty);
    void emitReport(ReportType type, const Order& order, Quantity lastQty = 0, Price lastPrice = 0.0, std::string msg = "");

public:
    MatchingEngine(size_t poolBlockSize = 8192, bool recordHistory = true);
    ~MatchingEngine() = default;

    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    // Listener callbacks
    void setTradeCallback(TradeCallback cb) { tradeCallback_ = std::move(cb); }
    void setExecutionReportCallback(ExecutionReportCallback cb) { reportCallback_ = std::move(cb); }

    // Core Matching Methods
    ExecutionReport submitOrder(const Order& orderRequest);
    bool cancelOrder(OrderID orderId);
    bool modifyOrder(OrderID orderId, Price newPrice, Quantity newQuantity);

    // Queries
    OrderBook& getOrderBook() noexcept { return orderBook_; }
    const OrderBook& getOrderBook() const noexcept { return orderBook_; }

    std::vector<Trade> getTradeHistory() const;
    std::vector<ExecutionReport> getReportHistory() const;
    size_t getTradeCount() const;

    void clear();
};

} // namespace NanoExchange

#endif // NANOEXCHANGE_MATCHINGENGINE_H
