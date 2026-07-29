#ifndef NANOEXCHANGE_ORDER_H
#define NANOEXCHANGE_ORDER_H

#include <cstdint>
#include <string>
#include <chrono>
#include <iostream>

namespace NanoExchange {

enum class Side : uint8_t {
    BUY,
    SELL
};

enum class OrderType : uint8_t {
    LIMIT,
    MARKET,
    IOC,  // Immediate-or-Cancel
    FOK   // Fill-or-Kill
};

enum class OrderStatus : uint8_t {
    NEW,
    PARTIALLY_FILLED,
    FILLED,
    CANCELLED,
    REJECTED
};

using OrderID  = uint64_t;
using TraderID = uint32_t;
using Price    = double;
using Quantity = uint32_t;
using TimePoint = uint64_t; // Nanoseconds timestamp

struct Order {
    OrderID orderId{0};
    TraderID traderId{0};
    Side side{Side::BUY};
    OrderType type{OrderType::LIMIT};
    Price price{0.0};
    Quantity quantity{0};
    Quantity filledQuantity{0};
    TimePoint timestamp{0};
    OrderStatus status{OrderStatus::NEW};

    Order() = default;

    Order(OrderID id, TraderID tId, Side s, OrderType t, Price p, Quantity q, TimePoint ts = getCurrentTimestamp())
        : orderId(id), traderId(tId), side(s), type(t), price(p), quantity(q), filledQuantity(0), timestamp(ts), status(OrderStatus::NEW) {}

    [[nodiscard]] Quantity getRemainingQuantity() const noexcept {
        return quantity - filledQuantity;
    }

    [[nodiscard]] bool isFilled() const noexcept {
        return filledQuantity >= quantity;
    }

    static TimePoint getCurrentTimestamp() noexcept {
        return static_cast<TimePoint>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch()
            ).count()
        );
    }
};

std::string sideToString(Side side);
std::string orderTypeToString(OrderType type);
std::string orderStatusToString(OrderStatus status);

std::ostream& operator<<(std::ostream& os, const Order& order);

} // namespace NanoExchange

#endif // NANOEXCHANGE_ORDER_H
