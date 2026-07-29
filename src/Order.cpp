#include "Order.h"
#include <iomanip>

namespace NanoExchange {

std::string sideToString(Side side) {
    switch (side) {
        case Side::BUY:  return "BUY";
        case Side::SELL: return "SELL";
    }
    return "UNKNOWN";
}

std::string orderTypeToString(OrderType type) {
    switch (type) {
        case OrderType::LIMIT:  return "LIMIT";
        case OrderType::MARKET: return "MARKET";
        case OrderType::IOC:    return "IOC";
        case OrderType::FOK:    return "FOK";
    }
    return "UNKNOWN";
}

std::string orderStatusToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::NEW:              return "NEW";
        case OrderStatus::PARTIALLY_FILLED: return "PARTIALLY_FILLED";
        case OrderStatus::FILLED:           return "FILLED";
        case OrderStatus::CANCELLED:        return "CANCELLED";
        case OrderStatus::REJECTED:         return "REJECTED";
    }
    return "UNKNOWN";
}

std::ostream& operator<<(std::ostream& os, const Order& order) {
    os << "Order[ID: " << order.orderId
       << ", Trader: " << order.traderId
       << ", Side: " << sideToString(order.side)
       << ", Type: " << orderTypeToString(order.type)
       << ", Price: " << std::fixed << std::setprecision(2) << order.price
       << ", Qty: " << order.quantity
       << ", Filled: " << order.filledQuantity
       << ", Status: " << orderStatusToString(order.status)
       << ", TS: " << order.timestamp << "]";
    return os;
}

} // namespace NanoExchange
