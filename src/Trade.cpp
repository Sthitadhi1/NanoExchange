#include "Trade.h"
#include <iomanip>

namespace NanoExchange {

std::ostream& operator<<(std::ostream& os, const Trade& trade) {
    os << "Trade[ID: " << trade.tradeId
       << ", BuyOrder: " << trade.buyOrderId
       << ", SellOrder: " << trade.sellOrderId
       << ", Buyer: " << trade.buyerTraderId
       << ", Seller: " << trade.sellerTraderId
       << ", Price: " << std::fixed << std::setprecision(2) << trade.price
       << ", Qty: " << trade.quantity
       << ", TS: " << trade.timestamp << "]";
    return os;
}

} // namespace NanoExchange
