#include "ExecutionReport.h"
#include <iomanip>

namespace NanoExchange {

std::string reportTypeToString(ReportType type) {
    switch (type) {
        case ReportType::ACCEPTED:         return "ACCEPTED";
        case ReportType::REJECTED:         return "REJECTED";
        case ReportType::FILLED:           return "FILLED";
        case ReportType::PARTIALLY_FILLED: return "PARTIALLY_FILLED";
        case ReportType::CANCELLED:        return "CANCELLED";
        case ReportType::MODIFIED:         return "MODIFIED";
    }
    return "UNKNOWN";
}

std::ostream& operator<<(std::ostream& os, const ExecutionReport& report) {
    os << "ExecutionReport[" << reportTypeToString(report.reportType)
       << " | OrderID: " << report.orderId
       << ", Trader: " << report.traderId
       << ", Side: " << sideToString(report.side)
       << ", Price: " << std::fixed << std::setprecision(2) << report.price
       << ", OrigQty: " << report.originalQuantity
       << ", Filled: " << report.filledQuantity
       << ", RemQty: " << report.remainingQuantity;
    if (report.lastExecutedQuantity > 0) {
        os << ", LastPrice: " << report.lastExecutedPrice
           << ", LastQty: " << report.lastExecutedQuantity;
    }
    if (!report.text.empty()) {
        os << ", Msg: \"" << report.text << "\"";
    }
    os << ", TS: " << report.timestamp << "]";
    return os;
}

} // namespace NanoExchange
