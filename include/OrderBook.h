#ifndef NANOEXCHANGE_ORDERBOOK_H
#define NANOEXCHANGE_ORDERBOOK_H

#include "Order.h"
#include "MemoryPool.h"
#include <map>
#include <list>
#include <unordered_map>
#include <vector>
#include <functional>
#include <iostream>
#include <memory>

namespace NanoExchange {

struct PriceLevelSummary {
    Price price{0.0};
    Quantity totalVolume{0};
    size_t orderCount{0};
};

struct BookDepth {
    std::vector<PriceLevelSummary> bids;
    std::vector<PriceLevelSummary> asks;
};

class OrderBook {
public:
    using OrderList = std::list<Order*>;

    struct PriceLevel {
        Price price{0.0};
        Quantity totalVolume{0};
        OrderList orders;
    };

    struct OrderLocation {
        Order* orderPtr{nullptr};
        Side side{Side::BUY};
        Price price{0.0};
        OrderList::iterator listIt;
    };

    using BidMap = std::map<Price, PriceLevel, std::greater<Price>>;
    using AskMap = std::map<Price, PriceLevel, std::less<Price>>;

private:
    BidMap bids_;
    AskMap asks_;
    std::unordered_map<OrderID, OrderLocation> orderIndex_;
    MemoryPool<Order>& memoryPool_;
    size_t totalOrdersCount_{0};

public:
    explicit OrderBook(MemoryPool<Order>& pool) : memoryPool_(pool) {}
    ~OrderBook();

    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    // Core Order Book Operations
    bool addOrder(Order* order);
    bool cancelOrder(OrderID orderId, Order*& cancelledOrderOut);
    bool modifyOrder(OrderID orderId, Price newPrice, Quantity newQuantity, Order*& modifiedOrderOut);

    // Queries
    [[nodiscard]] bool hasBids() const noexcept { return !bids_.empty(); }
    [[nodiscard]] bool hasAsks() const noexcept { return !asks_.empty(); }

    [[nodiscard]] Price getBestBid() const noexcept {
        return bids_.empty() ? 0.0 : bids_.begin()->first;
    }

    [[nodiscard]] Price getBestAsk() const noexcept {
        return asks_.empty() ? 0.0 : asks_.begin()->first;
    }

    [[nodiscard]] Quantity getBestBidVolume() const noexcept {
        return bids_.empty() ? 0 : bids_.begin()->second.totalVolume;
    }

    [[nodiscard]] Quantity getBestAskVolume() const noexcept {
        return asks_.empty() ? 0 : asks_.begin()->second.totalVolume;
    }

    [[nodiscard]] Price getSpread() const noexcept {
        if (bids_.empty() || asks_.empty()) return 0.0;
        return getBestAsk() - getBestBid();
    }

    [[nodiscard]] Order* findOrder(OrderID orderId) const {
        auto it = orderIndex_.find(orderId);
        if (it != orderIndex_.end()) {
            return it->second.orderPtr;
        }
        return nullptr;
    }

    [[nodiscard]] size_t totalOrders() const noexcept { return orderIndex_.size(); }

    void removeFromIndex(OrderID orderId) noexcept { orderIndex_.erase(orderId); }

    BidMap& getBids() noexcept { return bids_; }
    const BidMap& getBids() const noexcept { return bids_; }
    AskMap& getAsks() noexcept { return asks_; }
    const AskMap& getAsks() const noexcept { return asks_; }

    [[nodiscard]] BookDepth getDepth(size_t maxLevels = 5) const;
    void printBook(size_t maxLevels = 5) const;

    void clear();
};

} // namespace NanoExchange

#endif // NANOEXCHANGE_ORDERBOOK_H
