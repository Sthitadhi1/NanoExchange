#ifndef NANOEXCHANGE_TRADE_H
#define NANOEXCHANGE_TRADE_H

#include "Order.h"
#include <cstdint>
#include <string>
#include <iostream>

namespace NanoExchange {

using TradeID = uint64_t;

struct Trade {
    TradeID tradeId{0};
    OrderID buyOrderId{0};
    OrderID sellOrderId{0};
    TraderID buyerTraderId{0};
    TraderID sellerTraderId{0};
    Price price{0.0};
    Quantity quantity{0};
    TimePoint timestamp{0};

    Trade() = default;

    Trade(TradeID id, OrderID bId, OrderID sId, TraderID bTrader, TraderID sTrader, Price p, Quantity q, TimePoint ts = Order::getCurrentTimestamp())
        : tradeId(id), buyOrderId(bId), sellOrderId(sId), buyerTraderId(bTrader), sellerTraderId(sTrader), price(p), quantity(q), timestamp(ts) {}
};

std::ostream& operator<<(std::ostream& os, const Trade& trade);

} // namespace NanoExchange

#endif // NANOEXCHANGE_TRADE_H
