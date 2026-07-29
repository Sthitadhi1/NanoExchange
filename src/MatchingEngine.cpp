#include "MatchingEngine.h"
#include "Logger.h"
#include <algorithm>

namespace NanoExchange {

MatchingEngine::MatchingEngine(size_t poolBlockSize, bool recordHistory)
    : memoryPool_(false), orderBook_(memoryPool_), recordHistory_(recordHistory) {
    (void)poolBlockSize;
}

void MatchingEngine::clear() {
    std::lock_guard<std::mutex> lock(engineMutex_);
    orderBook_.clear();
    tradeHistory_.clear();
    reportHistory_.clear();
    nextTradeId_.store(1);
}

void MatchingEngine::emitTrade(OrderID buyId, OrderID sellId, TraderID buyer, TraderID seller, Price price, Quantity qty) {
    Trade trade(nextTradeId_++, buyId, sellId, buyer, seller, price, qty);
    
    if (recordHistory_) {
        tradeHistory_.push_back(trade);
    }

    if (tradeCallback_) {
        tradeCallback_(trade);
    }
}

void MatchingEngine::emitReport(ReportType type, const Order& order, Quantity lastQty, Price lastPrice, std::string msg) {
    ExecutionReport report(type, order, lastQty, lastPrice, std::move(msg));

    if (recordHistory_) {
        reportHistory_.push_back(report);
    }

    if (reportCallback_) {
        reportCallback_(report);
    }
}

bool MatchingEngine::checkFOKAvailable(const Order* order) const {
    Quantity required = order->quantity;
    Quantity available = 0;

    if (order->side == Side::BUY) {
        for (const auto& [price, level] : orderBook_.getAsks()) {
            if (order->type == OrderType::LIMIT && price > order->price) break;
            available += level.totalVolume;
            if (available >= required) return true;
        }
    } else { // SELL
        for (const auto& [price, level] : orderBook_.getBids()) {
            if (order->type == OrderType::LIMIT && price < order->price) break;
            available += level.totalVolume;
            if (available >= required) return true;
        }
    }
    return false;
}

ExecutionReport MatchingEngine::submitOrder(const Order& orderRequest) {
    std::lock_guard<std::mutex> lock(engineMutex_);

    // Validation
    if (orderRequest.quantity == 0 || (orderRequest.type == OrderType::LIMIT && orderRequest.price <= 0.0)) {
        Order invalidOrder = orderRequest;
        invalidOrder.status = OrderStatus::REJECTED;
        ExecutionReport rej(ReportType::REJECTED, invalidOrder, 0, 0.0, "Invalid price or quantity");
        if (recordHistory_) reportHistory_.push_back(rej);
        return rej;
    }

    // Check Fill-or-Kill pre-condition
    if (orderRequest.type == OrderType::FOK) {
        if (!checkFOKAvailable(&orderRequest)) {
            Order rejected = orderRequest;
            rejected.status = OrderStatus::REJECTED;
            ExecutionReport rej(ReportType::REJECTED, rejected, 0, 0.0, "FOK liquidity insufficient");
            if (recordHistory_) reportHistory_.push_back(rej);
            return rej;
        }
    }

    // Allocate order in MemoryPool
    Order* incoming = memoryPool_.allocate(orderRequest);
    emitReport(ReportType::ACCEPTED, *incoming);

    if (incoming->side == Side::BUY) {
        processBuyOrder(incoming);
    } else {
        processSellOrder(incoming);
    }

    ExecutionReport finalReport;
    if (incoming->isFilled()) {
        incoming->status = OrderStatus::FILLED;
        finalReport = ExecutionReport(ReportType::FILLED, *incoming);
        emitReport(ReportType::FILLED, *incoming);
        memoryPool_.deallocate(incoming);
    } else if (incoming->type == OrderType::IOC || incoming->type == OrderType::MARKET || incoming->type == OrderType::FOK) {
        // Expire remaining quantity for immediate execution types
        Quantity filled = incoming->filledQuantity;
        if (filled > 0) {
            incoming->status = OrderStatus::PARTIALLY_FILLED;
            emitReport(ReportType::PARTIALLY_FILLED, *incoming);
        }
        incoming->status = OrderStatus::CANCELLED;
        finalReport = ExecutionReport(ReportType::CANCELLED, *incoming, 0, 0.0, "Unfilled portion expired");
        emitReport(ReportType::CANCELLED, *incoming, 0, 0.0, "Unfilled portion expired");
        memoryPool_.deallocate(incoming);
    } else {
        // LIMIT order with remaining quantity: add to order book
        if (incoming->filledQuantity > 0) {
            incoming->status = OrderStatus::PARTIALLY_FILLED;
            emitReport(ReportType::PARTIALLY_FILLED, *incoming);
        }
        orderBook_.addOrder(incoming);
        finalReport = ExecutionReport(incoming->filledQuantity > 0 ? ReportType::PARTIALLY_FILLED : ReportType::ACCEPTED, *incoming);
    }

    return finalReport;
}

void MatchingEngine::processBuyOrder(Order* incoming) {
    auto& asks = orderBook_.getAsks();

    auto levelIt = asks.begin();
    while (levelIt != asks.end() && !incoming->isFilled()) {
        Price askPrice = levelIt->first;
        
        // Match condition check
        if (incoming->type == OrderType::LIMIT && askPrice > incoming->price) {
            break; // No crossing ask available
        }

        auto& ordersList = levelIt->second.orders;
        auto orderIt = ordersList.begin();

        while (orderIt != ordersList.end() && !incoming->isFilled()) {
            Order* maker = *orderIt;
            Quantity matchQty = std::min(incoming->getRemainingQuantity(), maker->getRemainingQuantity());
            Price execPrice = askPrice;

            incoming->filledQuantity += matchQty;
            maker->filledQuantity += matchQty;

            levelIt->second.totalVolume -= matchQty;

            // Emit trade record
            emitTrade(incoming->orderId, maker->orderId, incoming->traderId, maker->traderId, execPrice, matchQty);

            // Report maker fill
            if (maker->isFilled()) {
                maker->status = OrderStatus::FILLED;
                emitReport(ReportType::FILLED, *maker, matchQty, execPrice);
                
                Order* dummy = nullptr;
                orderBook_.cancelOrder(maker->orderId, dummy);
                memoryPool_.deallocate(maker);
                
                orderIt = ordersList.begin(); // list updated by cancelOrder
            } else {
                maker->status = OrderStatus::PARTIALLY_FILLED;
                emitReport(ReportType::PARTIALLY_FILLED, *maker, matchQty, execPrice);
                ++orderIt;
            }
        }

        levelIt = asks.begin(); // Refresh level iterator
    }
}

void MatchingEngine::processSellOrder(Order* incoming) {
    auto& bids = orderBook_.getBids();

    auto levelIt = bids.begin();
    while (levelIt != bids.end() && !incoming->isFilled()) {
        Price bidPrice = levelIt->first;

        // Match condition check
        if (incoming->type == OrderType::LIMIT && bidPrice < incoming->price) {
            break; // No crossing bid available
        }

        auto& ordersList = levelIt->second.orders;
        auto orderIt = ordersList.begin();

        while (orderIt != ordersList.end() && !incoming->isFilled()) {
            Order* maker = *orderIt;
            Quantity matchQty = std::min(incoming->getRemainingQuantity(), maker->getRemainingQuantity());
            Price execPrice = bidPrice;

            incoming->filledQuantity += matchQty;
            maker->filledQuantity += matchQty;

            levelIt->second.totalVolume -= matchQty;

            // Emit trade record
            emitTrade(maker->orderId, incoming->orderId, maker->traderId, incoming->traderId, execPrice, matchQty);

            // Report maker fill
            if (maker->isFilled()) {
                maker->status = OrderStatus::FILLED;
                emitReport(ReportType::FILLED, *maker, matchQty, execPrice);

                Order* dummy = nullptr;
                orderBook_.cancelOrder(maker->orderId, dummy);
                memoryPool_.deallocate(maker);

                orderIt = ordersList.begin(); // list updated by cancelOrder
            } else {
                maker->status = OrderStatus::PARTIALLY_FILLED;
                emitReport(ReportType::PARTIALLY_FILLED, *maker, matchQty, execPrice);
                ++orderIt;
            }
        }

        levelIt = bids.begin(); // Refresh level iterator
    }
}

bool MatchingEngine::cancelOrder(OrderID orderId) {
    std::lock_guard<std::mutex> lock(engineMutex_);
    Order* cancelledOrder = nullptr;
    if (orderBook_.cancelOrder(orderId, cancelledOrder)) {
        emitReport(ReportType::CANCELLED, *cancelledOrder);
        memoryPool_.deallocate(cancelledOrder);
        return true;
    }
    return false;
}

bool MatchingEngine::modifyOrder(OrderID orderId, Price newPrice, Quantity newQuantity) {
    std::lock_guard<std::mutex> lock(engineMutex_);
    Order* modifiedOrder = nullptr;
    if (orderBook_.modifyOrder(orderId, newPrice, newQuantity, modifiedOrder)) {
        emitReport(ReportType::MODIFIED, *modifiedOrder);
        return true;
    }
    return false;
}

std::vector<Trade> MatchingEngine::getTradeHistory() const {
    std::lock_guard<std::mutex> lock(engineMutex_);
    return tradeHistory_;
}

std::vector<ExecutionReport> MatchingEngine::getReportHistory() const {
    std::lock_guard<std::mutex> lock(engineMutex_);
    return reportHistory_;
}

size_t MatchingEngine::getTradeCount() const {
    std::lock_guard<std::mutex> lock(engineMutex_);
    return tradeHistory_.size();
}

} // namespace NanoExchange
