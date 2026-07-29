#ifndef NANOEXCHANGE_ORDERMANAGER_H
#define NANOEXCHANGE_ORDERMANAGER_H

#include "Order.h"
#include "MatchingEngine.h"
#include <atomic>
#include <unordered_map>
#include <vector>
#include <mutex>

namespace NanoExchange {

class OrderManager {
private:
    MatchingEngine& matchingEngine_;
    std::atomic<OrderID> nextOrderId_{1};
    std::unordered_map<TraderID, std::vector<OrderID>> traderOrders_;
    mutable std::mutex managerMutex_;

public:
    explicit OrderManager(MatchingEngine& engine) : matchingEngine_(engine) {}

    OrderID generateNextOrderId() noexcept {
        return nextOrderId_++;
    }

    ExecutionReport placeLimitOrder(TraderID traderId, Side side, Price price, Quantity quantity);
    ExecutionReport placeMarketOrder(TraderID traderId, Side side, Quantity quantity);
    ExecutionReport placeIOCOrder(TraderID traderId, Side side, Price price, Quantity quantity);
    ExecutionReport placeFOKOrder(TraderID traderId, Side side, Price price, Quantity quantity);

    bool cancelOrder(OrderID orderId);
    bool modifyOrder(OrderID orderId, Price newPrice, Quantity newQuantity);

    std::vector<OrderID> getTraderOrders(TraderID traderId) const;
};

} // namespace NanoExchange

#endif // NANOEXCHANGE_ORDERMANAGER_H
