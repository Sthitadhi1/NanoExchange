#ifndef NANOEXCHANGE_EXECUTIONREPORT_H
#define NANOEXCHANGE_EXECUTIONREPORT_H

#include "Order.h"
#include <string>
#include <iostream>

namespace NanoExchange {

enum class ReportType : uint8_t {
    ACCEPTED,
    REJECTED,
    FILLED,
    PARTIALLY_FILLED,
    CANCELLED,
    MODIFIED
};

struct ExecutionReport {
    ReportType reportType{ReportType::ACCEPTED};
    OrderID orderId{0};
    TraderID traderId{0};
    Side side{Side::BUY};
    Price price{0.0};
    Quantity originalQuantity{0};
    Quantity filledQuantity{0};
    Quantity remainingQuantity{0};
    Price lastExecutedPrice{0.0};
    Quantity lastExecutedQuantity{0};
    std::string text;
    TimePoint timestamp{0};

    ExecutionReport() = default;

    ExecutionReport(ReportType type, const Order& order, Quantity lastQty = 0, Price lastPrice = 0.0, std::string msg = "")
        : reportType(type),
          orderId(order.orderId),
          traderId(order.traderId),
          side(order.side),
          price(order.price),
          originalQuantity(order.quantity),
          filledQuantity(order.filledQuantity),
          remainingQuantity(order.getRemainingQuantity()),
          lastExecutedPrice(lastPrice),
          lastExecutedQuantity(lastQty),
          text(std::move(msg)),
          timestamp(Order::getCurrentTimestamp()) {}
};

std::string reportTypeToString(ReportType type);
std::ostream& operator<<(std::ostream& os, const ExecutionReport& report);

} // namespace NanoExchange

#endif // NANOEXCHANGE_EXECUTIONREPORT_H
