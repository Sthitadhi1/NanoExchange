#include "OrderBook.h"
#include <iomanip>

namespace NanoExchange {

OrderBook::~OrderBook() {
    clear();
}

void OrderBook::clear() {
    for (auto& [id, loc] : orderIndex_) {
        memoryPool_.deallocate(loc.orderPtr);
    }
    orderIndex_.clear();
    bids_.clear();
    asks_.clear();
}

bool OrderBook::addOrder(Order* order) {
    if (!order || orderIndex_.find(order->orderId) != orderIndex_.end()) {
        return false;
    }

    Quantity qty = order->getRemainingQuantity();
    if (qty == 0) return false;

    if (order->side == Side::BUY) {
        PriceLevel& level = bids_[order->price];
        level.price = order->price;
        level.totalVolume += qty;
        level.orders.push_back(order);

        OrderList::iterator it = std::prev(level.orders.end());
        orderIndex_[order->orderId] = OrderLocation{order, Side::BUY, order->price, it};
    } else { // Side::SELL
        PriceLevel& level = asks_[order->price];
        level.price = order->price;
        level.totalVolume += qty;
        level.orders.push_back(order);

        OrderList::iterator it = std::prev(level.orders.end());
        orderIndex_[order->orderId] = OrderLocation{order, Side::SELL, order->price, it};
    }

    return true;
}

bool OrderBook::cancelOrder(OrderID orderId, Order*& cancelledOrderOut) {
    auto indexIt = orderIndex_.find(orderId);
    if (indexIt == orderIndex_.end()) {
        cancelledOrderOut = nullptr;
        return false;
    }

    OrderLocation loc = indexIt->second;
    cancelledOrderOut = loc.orderPtr;
    Quantity remaining = loc.orderPtr->getRemainingQuantity();

    if (loc.side == Side::BUY) {
        auto levelIt = bids_.find(loc.price);
        if (levelIt != bids_.end()) {
            levelIt->second.orders.erase(loc.listIt);
            if (levelIt->second.totalVolume >= remaining) {
                levelIt->second.totalVolume -= remaining;
            } else {
                levelIt->second.totalVolume = 0;
            }
            if (levelIt->second.orders.empty()) {
                bids_.erase(levelIt);
            }
        }
    } else { // SELL
        auto levelIt = asks_.find(loc.price);
        if (levelIt != asks_.end()) {
            levelIt->second.orders.erase(loc.listIt);
            if (levelIt->second.totalVolume >= remaining) {
                levelIt->second.totalVolume -= remaining;
            } else {
                levelIt->second.totalVolume = 0;
            }
            if (levelIt->second.orders.empty()) {
                asks_.erase(levelIt);
            }
        }
    }

    cancelledOrderOut->status = OrderStatus::CANCELLED;
    orderIndex_.erase(indexIt);
    return true;
}

bool OrderBook::modifyOrder(OrderID orderId, Price newPrice, Quantity newQuantity, Order*& modifiedOrderOut) {
    auto indexIt = orderIndex_.find(orderId);
    if (indexIt == orderIndex_.end()) {
        modifiedOrderOut = nullptr;
        return false;
    }

    OrderLocation loc = indexIt->second;
    Order* order = loc.orderPtr;

    if (newQuantity <= order->filledQuantity) {
        // Requested quantity is less than or equal to already filled
        return false;
    }

    bool priceChanged = (newPrice != order->price);
    bool qtyIncreased = (newQuantity > order->quantity);

    if (!priceChanged && !qtyIncreased) {
        // Quantity decreased at same price: keep price-time priority!
        Quantity qtyDiff = order->quantity - newQuantity;
        order->quantity = newQuantity;

        if (loc.side == Side::BUY) {
            auto levelIt = bids_.find(loc.price);
            if (levelIt != bids_.end() && levelIt->second.totalVolume >= qtyDiff) {
                levelIt->second.totalVolume -= qtyDiff;
            }
        } else {
            auto levelIt = asks_.find(loc.price);
            if (levelIt != asks_.end() && levelIt->second.totalVolume >= qtyDiff) {
                levelIt->second.totalVolume -= qtyDiff;
            }
        }

        order->status = OrderStatus::NEW;
        modifiedOrderOut = order;
        return true;
    }

    // Otherwise price changed or quantity increased: must reset priority
    Order* dummy = nullptr;
    cancelOrder(orderId, dummy);

    order->price = newPrice;
    order->quantity = newQuantity;
    order->timestamp = Order::getCurrentTimestamp();
    order->status = OrderStatus::NEW;

    addOrder(order);
    modifiedOrderOut = order;
    return true;
}

BookDepth OrderBook::getDepth(size_t maxLevels) const {
    BookDepth depth;

    size_t count = 0;
    for (const auto& [price, level] : bids_) {
        if (count++ >= maxLevels) break;
        depth.bids.push_back(PriceLevelSummary{price, level.totalVolume, level.orders.size()});
    }

    count = 0;
    for (const auto& [price, level] : asks_) {
        if (count++ >= maxLevels) break;
        depth.asks.push_back(PriceLevelSummary{price, level.totalVolume, level.orders.size()});
    }

    return depth;
}

void OrderBook::printBook(size_t maxLevels) const {
    BookDepth depth = getDepth(maxLevels);

    std::cout << "\n===================================================\n";
    std::cout << "                 NANOEXCHANGE BOOK                 \n";
    std::cout << "===================================================\n";
    std::cout << "  ASK BOOK (SELL ORDERS)\n";
    std::cout << "  " << std::setw(12) << "Price" << " | " << std::setw(10) << "Volume" << " | " << std::setw(8) << "Orders" << "\n";
    std::cout << "  -------------------------------------------------\n";

    // Print asks in descending order for natural top-of-book view
    for (auto it = depth.asks.rbegin(); it != depth.asks.rend(); ++it) {
        std::cout << "  " << std::setw(12) << std::fixed << std::setprecision(2) << it->price
                  << " | " << std::setw(10) << it->totalVolume
                  << " | " << std::setw(8) << it->orderCount << "\n";
    }

    if (depth.asks.empty()) {
        std::cout << "  [NO ASKS]\n";
    }

    std::cout << "  -------------------------------------------------\n";
    if (!depth.bids.empty() && !depth.asks.empty()) {
        std::cout << "  SPREAD: " << std::fixed << std::setprecision(2) << getSpread() << "\n";
    } else {
        std::cout << "  SPREAD: N/A\n";
    }
    std::cout << "  -------------------------------------------------\n";
    std::cout << "  BID BOOK (BUY ORDERS)\n";
    std::cout << "  " << std::setw(12) << "Price" << " | " << std::setw(10) << "Volume" << " | " << std::setw(8) << "Orders" << "\n";
    std::cout << "  -------------------------------------------------\n";

    for (const auto& level : depth.bids) {
        std::cout << "  " << std::setw(12) << std::fixed << std::setprecision(2) << level.price
                  << " | " << std::setw(10) << level.totalVolume
                  << " | " << std::setw(8) << level.orderCount << "\n";
    }

    if (depth.bids.empty()) {
        std::cout << "  [NO BIDS]\n";
    }

    std::cout << "===================================================\n\n";
}

} // namespace NanoExchange
