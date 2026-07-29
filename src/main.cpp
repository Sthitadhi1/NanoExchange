#include "OrderManager.h"
#include "MatchingEngine.h"
#include "MarketSimulator.h"
#include "Statistics.h"
#include "Logger.h"
#include <iostream>
#include <limits>
#include <string>

using namespace NanoExchange;

void printBanner() {
    std::cout << "=========================================================================\n";
    std::cout << "   NANOEXCHANGE - Ultra-Low Latency C++ Limit Order Book & Exchange     \n";
    std::cout << "=========================================================================\n";
}

void printMenu() {
    std::cout << "\n[MAIN MENU]\n";
    std::cout << "  1. Submit Limit Order\n";
    std::cout << "  2. Submit Market Order\n";
    std::cout << "  3. Submit Immediate-or-Cancel (IOC) Order\n";
    std::cout << "  4. Submit Fill-or-Kill (FOK) Order\n";
    std::cout << "  5. Cancel Active Order\n";
    std::cout << "  6. Modify Active Order\n";
    std::cout << "  7. Display Order Book Depth\n";
    std::cout << "  8. Run Market Simulator Benchmark\n";
    std::cout << "  9. View Exchange Statistics & Latency Profile\n";
    std::cout << " 10. Export Statistics to CSV\n";
    std::cout << " 11. Exit\n";
    std::cout << "Enter option (1-11): ";
}

int main() {
    // Disable console logging during manual interactive sessions to keep clean UI
    Logger::getInstance().setLogLevel(LogLevel::INFO);

    MatchingEngine matchingEngine;
    OrderManager orderManager(matchingEngine);
    StatisticsEngine statsEngine;

    // Attach trade recording callback to statistics engine
    matchingEngine.setTradeCallback([&statsEngine](const Trade& trade) {
        statsEngine.recordTrade(trade.quantity, trade.price);
    });

    matchingEngine.setExecutionReportCallback([](const ExecutionReport& report) {
        if (report.reportType == ReportType::FILLED || report.reportType == ReportType::PARTIALLY_FILLED) {
            std::cout << "  >>> [EXECUTION] " << report << "\n";
        }
    });

    printBanner();

    int choice = 0;
    while (true) {
        printMenu();
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number between 1 and 11.\n";
            continue;
        }

        if (choice == 11) {
            std::cout << "\nExiting NanoExchange. Goodbye!\n";
            break;
        }

        switch (choice) {
            case 1: { // Limit Order
                TraderID traderId;
                char sideChar;
                Price price;
                Quantity qty;

                std::cout << "Enter Trader ID: "; std::cin >> traderId;
                std::cout << "Enter Side (B = BUY, S = SELL): "; std::cin >> sideChar;
                std::cout << "Enter Price: "; std::cin >> price;
                std::cout << "Enter Quantity: "; std::cin >> qty;

                Side side = (sideChar == 'B' || sideChar == 'b') ? Side::BUY : Side::SELL;

                auto t0 = std::chrono::high_resolution_clock::now();
                ExecutionReport report = orderManager.placeLimitOrder(traderId, side, price, qty);
                auto t1 = std::chrono::high_resolution_clock::now();
                double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
                statsEngine.recordLatency(durNs);

                std::cout << "\nResult: " << report << "\n";
                break;
            }
            case 2: { // Market Order
                TraderID traderId;
                char sideChar;
                Quantity qty;

                std::cout << "Enter Trader ID: "; std::cin >> traderId;
                std::cout << "Enter Side (B = BUY, S = SELL): "; std::cin >> sideChar;
                std::cout << "Enter Quantity: "; std::cin >> qty;

                Side side = (sideChar == 'B' || sideChar == 'b') ? Side::BUY : Side::SELL;

                auto t0 = std::chrono::high_resolution_clock::now();
                ExecutionReport report = orderManager.placeMarketOrder(traderId, side, qty);
                auto t1 = std::chrono::high_resolution_clock::now();
                double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
                statsEngine.recordLatency(durNs);

                std::cout << "\nResult: " << report << "\n";
                break;
            }
            case 3: { // IOC Order
                TraderID traderId;
                char sideChar;
                Price price;
                Quantity qty;

                std::cout << "Enter Trader ID: "; std::cin >> traderId;
                std::cout << "Enter Side (B = BUY, S = SELL): "; std::cin >> sideChar;
                std::cout << "Enter Price: "; std::cin >> price;
                std::cout << "Enter Quantity: "; std::cin >> qty;

                Side side = (sideChar == 'B' || sideChar == 'b') ? Side::BUY : Side::SELL;

                auto t0 = std::chrono::high_resolution_clock::now();
                ExecutionReport report = orderManager.placeIOCOrder(traderId, side, price, qty);
                auto t1 = std::chrono::high_resolution_clock::now();
                double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
                statsEngine.recordLatency(durNs);

                std::cout << "\nResult: " << report << "\n";
                break;
            }
            case 4: { // FOK Order
                TraderID traderId;
                char sideChar;
                Price price;
                Quantity qty;

                std::cout << "Enter Trader ID: "; std::cin >> traderId;
                std::cout << "Enter Side (B = BUY, S = SELL): "; std::cin >> sideChar;
                std::cout << "Enter Price: "; std::cin >> price;
                std::cout << "Enter Quantity: "; std::cin >> qty;

                Side side = (sideChar == 'B' || sideChar == 'b') ? Side::BUY : Side::SELL;

                auto t0 = std::chrono::high_resolution_clock::now();
                ExecutionReport report = orderManager.placeFOKOrder(traderId, side, price, qty);
                auto t1 = std::chrono::high_resolution_clock::now();
                double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
                statsEngine.recordLatency(durNs);

                std::cout << "\nResult: " << report << "\n";
                break;
            }
            case 5: { // Cancel Order
                OrderID orderId;
                std::cout << "Enter Order ID to cancel: "; std::cin >> orderId;

                auto t0 = std::chrono::high_resolution_clock::now();
                bool ok = orderManager.cancelOrder(orderId);
                auto t1 = std::chrono::high_resolution_clock::now();
                double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
                statsEngine.recordLatency(durNs);

                if (ok) {
                    std::cout << "Successfully cancelled Order ID: " << orderId << "\n";
                } else {
                    std::cout << "Order ID " << orderId << " not found or already filled/cancelled.\n";
                }
                break;
            }
            case 6: { // Modify Order
                OrderID orderId;
                Price newPrice;
                Quantity newQty;

                std::cout << "Enter Order ID to modify: "; std::cin >> orderId;
                std::cout << "Enter New Price: "; std::cin >> newPrice;
                std::cout << "Enter New Quantity: "; std::cin >> newQty;

                auto t0 = std::chrono::high_resolution_clock::now();
                bool ok = orderManager.modifyOrder(orderId, newPrice, newQty);
                auto t1 = std::chrono::high_resolution_clock::now();
                double durNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
                statsEngine.recordLatency(durNs);

                if (ok) {
                    std::cout << "Successfully modified Order ID: " << orderId << "\n";
                } else {
                    std::cout << "Modification failed for Order ID " << orderId << "\n";
                }
                break;
            }
            case 7: { // Display Order Book
                matchingEngine.getOrderBook().printBook();
                break;
            }
            case 8: { // Run Market Simulator Benchmark
                size_t numOrders = 100000;
                std::cout << "Enter total orders to simulate (default 100000): ";
                if (std::cin >> numOrders && numOrders > 0) {} else { numOrders = 100000; }

                SimulatorConfig config;
                config.totalOrders = numOrders;
                config.numThreads = 2;

                MarketSimulator simulator(orderManager, statsEngine, config);
                std::cout << "\nRunning simulation of " << numOrders << " orders...\n";
                simulator.runSimulation();
                std::cout << "Simulation Complete!\n";
                statsEngine.printReport();
                break;
            }
            case 9: { // View Exchange Statistics
                statsEngine.printReport();
                break;
            }
            case 10: { // Export CSV
                std::string filename = "data/statistics_report.csv";
                if (statsEngine.exportToCSV(filename)) {
                    std::cout << "Statistics successfully exported to " << filename << "\n";
                } else {
                    std::cout << "Failed to export statistics to " << filename << "\n";
                }
                break;
            }
            default:
                std::cout << "Invalid choice. Enter 1-11.\n";
                break;
        }
    }

    return 0;
}
