#include "OrderManager.h"
#include "Logger.h"

namespace NanoExchange {

ExecutionReport OrderManager::placeLimitOrder(TraderID traderId, Side side, Price price, Quantity quantity) {
    OrderID id = generateNextOrderId();
    Order order(id, traderId, side, OrderType::LIMIT, price, quantity);

    {
        std::lock_guard<std::mutex> lock(managerMutex_);
        traderOrders_[traderId].push_back(id);
    }

    LOG_DEBUG("OrderManager: Placed Limit Order " + std::to_string(id) + " for Trader " + std::to_string(traderId));
    return matchingEngine_.submitOrder(order);
}

ExecutionReport OrderManager::placeMarketOrder(TraderID traderId, Side side, Quantity quantity) {
    OrderID id = generateNextOrderId();
    Order order(id, traderId, side, OrderType::MARKET, 0.0, quantity);

    {
        std::lock_guard<std::mutex> lock(managerMutex_);
        traderOrders_[traderId].push_back(id);
    }

    LOG_DEBUG("OrderManager: Placed Market Order " + std::to_string(id) + " for Trader " + std::to_string(traderId));
    return matchingEngine_.submitOrder(order);
}

ExecutionReport OrderManager::placeIOCOrder(TraderID traderId, Side side, Price price, Quantity quantity) {
    OrderID id = generateNextOrderId();
    Order order(id, traderId, side, OrderType::IOC, price, quantity);

    {
        std::lock_guard<std::mutex> lock(managerMutex_);
        traderOrders_[traderId].push_back(id);
    }

    LOG_DEBUG("OrderManager: Placed IOC Order " + std::to_string(id) + " for Trader " + std::to_string(traderId));
    return matchingEngine_.submitOrder(order);
}

ExecutionReport OrderManager::placeFOKOrder(TraderID traderId, Side side, Price price, Quantity quantity) {
    OrderID id = generateNextOrderId();
    Order order(id, traderId, side, OrderType::FOK, price, quantity);

    {
        std::lock_guard<std::mutex> lock(managerMutex_);
        traderOrders_[traderId].push_back(id);
    }

    LOG_DEBUG("OrderManager: Placed FOK Order " + std::to_string(id) + " for Trader " + std::to_string(traderId));
    return matchingEngine_.submitOrder(order);
}

bool OrderManager::cancelOrder(OrderID orderId) {
    LOG_DEBUG("OrderManager: Cancel request for Order " + std::to_string(orderId));
    return matchingEngine_.cancelOrder(orderId);
}

bool OrderManager::modifyOrder(OrderID orderId, Price newPrice, Quantity newQuantity) {
    LOG_DEBUG("OrderManager: Modify request for Order " + std::to_string(orderId));
    return matchingEngine_.modifyOrder(orderId, newPrice, newQuantity);
}

std::vector<OrderID> OrderManager::getTraderOrders(TraderID traderId) const {
    std::lock_guard<std::mutex> lock(managerMutex_);
    auto it = traderOrders_.find(traderId);
    if (it != traderOrders_.end()) {
        return it->second;
    }
    return {};
}

} // namespace NanoExchange
