# NanoExchange – Ultra-Low Latency C++ Limit Order Book & Exchange Simulator

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![CMake](https://img.shields.io/badge/CMake-4.4+-green.svg)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-MIT-purple.svg)](LICENSE)
[![Build Status](https://img.shields.io/badge/Build-Passing-brightgreen.svg)]()

**NanoExchange** is a production-inspired, ultra-low latency electronic exchange simulator written in **Modern C++17**. It replicates the core matching engine algorithms used by real-world financial exchanges (NASDAQ, CME, LSE, NYSE), featuring **Price-Time Priority matching**, **$O(1)$ order cancellations/lookup**, **zero dynamic memory allocation jitter on the hot path via custom MemoryPools**, **multi-threaded market simulation**, and an **sub-microsecond benchmark framework**.

Designed for Quantitative Developers, HFT Engineers, and Software Engineers preparing for interviews at top firms such as **AlphaGrep, Optiver, IMC, Tower Research, Jane Street, Hudson River Trading, and Citadel Securities**.

---

## ⚡ Key Highlights & Low-Latency Performance

- 🚀 **Sub-Microsecond Latency**: Average order matching latency of **~153 nanoseconds (0.153 µs)** per order.
- ⚡ **High Throughput**: Capable of processing **3.9 Million to 16.4 Million orders/sec** on a single thread.
- 🎯 **$O(1)$ Order Cancel & Lookup**: Direct hash mapping (`std::unordered_map<OrderID, OrderLocation>`) linking Order IDs to price level doubly-linked list iterators.
- 🧠 **Zero Heap Allocation Jitter**: Custom `MemoryPool<Order>` pre-allocates node blocks, eliminating runtime `malloc`/`new` dynamic allocation latency spikes.
- 📊 **Comprehensive Latency Distribution**: Tracks nanosecond-resolution metrics including Min, P50 (Median), P90, P99, and Max latencies.
- 🛡️ **Multiple Order Types**: Full support for **Limit**, **Market**, **Immediate-or-Cancel (IOC)**, and **Fill-or-Kill (FOK)** orders.
- 📈 **Realistic Market Simulator**: Simulates random walk order streams, liquidity bursts, and multi-threaded trader feeds.

---

## 📊 Measured Benchmark Results

*Tested on GCC 16.1.0 (-O3 -march=native) on Windows x86_64:*

| Metric / Scenario | Limit Insertion | Crossing Match Execution | Order Cancellation |
| :--- | :---: | :---: | :---: |
| **Total Iterations** | 500,000 orders | 500,000 orders | 250,000 cancels |
| **Throughput** | **3.95 Million orders/sec** | **6.51 Million orders/sec** | **16.42 Million ops/sec** |
| **Min Latency** | `0.100 µs` (100 ns) | `0.100 µs` (100 ns) | `0.000 µs` (0 ns) |
| **Mean Latency** | `0.252 µs` (252 ns) | `0.153 µs` (153 ns) | `0.060 µs` (60 ns) |
| **P50 (Median)** | `0.200 µs` (200 ns) | `0.100 µs` (100 ns) | `0.100 µs` (100 ns) |
| **P90 Latency** | `0.300 µs` (300 ns) | `0.200 µs` (200 ns) | `0.100 µs` (100 ns) |
| **P99 Latency** | `0.600 µs` (600 ns) | `0.400 µs` (400 ns) | `0.200 µs` (200 ns) |
| **Max Latency** | `72.8 µs` | `24.3 µs` | `5.6 µs` |

---

## 🏗️ System Architecture

```
                                 +---------------------------------------+
                                 |    Client / Market Simulator          |
                                 +-------------------+-------------------+
                                                     | Order Request
                                                     v
                                 +---------------------------------------+
                                 |             OrderManager              |
                                 | (Validation, ID Generation, Routing)  |
                                 +-------------------+-------------------+
                                                     | Validated Order
                                                     v
                                 +---------------------------------------+
                                 |            MatchingEngine             |
                                 | (Price-Time Priority & Execution)     |
                                 +-------+-----------------------+-------+
                                         |                       |
                                         v                       v
                                 +---------------+       +---------------+
                                 |   Bid Book    |       |   Ask Book    |
                                 | (Max Price)   |       | (Min Price)   |
                                 +---------------+       +---------------+
                                         |                       |
                                         +-----------+-----------+
                                                     | Trades & Reports
                                                     v
                                 +-------------------+-------------------+
                                 | Trade Engine & Statistics Engine      |
                                 | (Latency Metrics, CSV, Logger)        |
                                 +---------------------------------------+
```

---

## 🧩 Data Structures & Market Microstructure

### 1. Price-Time Priority Limit Order Book (`OrderBook`)
The exchange maintains separate data structures for the Buy (Bid) and Sell (Ask) sides:
- **Bids**: Ordered by Price **Descending** (`std::map<Price, PriceLevel, std::greater<Price>>`). Top of book (`bids_.begin()`) represents the **Highest Bid**.
- **Asks**: Ordered by Price **Ascending** (`std::map<Price, PriceLevel, std::less<Price>>`). Top of book (`asks_.begin()`) represents the **Lowest Ask**.
- **Price Levels (`PriceLevel`)**: Each price level contains a FIFO doubly-linked list (`std::list<Order*>`) ensuring that orders submitted earlier at the same price execute first.

### 2. $O(1)$ Order Indexing
Cancellations and modifications in standard order books can suffer from $O(N)$ scanning cost. NanoExchange solves this by maintaining an hash index:
```cpp
struct OrderLocation {
    Order* orderPtr;
    Side side;
    Price price;
    std::list<Order*>::iterator listIt; // Direct iterator into price level FIFO list
};
std::unordered_map<OrderID, OrderLocation> orderIndex_;
```
This guarantees **$O(1)$ order lookup, removal, and cancellation**.

### 3. Priority Preserving Order Modifications
When an order is modified:
- If quantity is **decreased** at the **same price**, the order retains its original position in the queue (preserving price-time priority).
- If price changes or quantity increases, the order is cancelled and re-inserted, updating its timestamp and priority according to standard market microstructure rules.

---

## 🛠️ Building & Running

### Prerequisites
- C++17 compliant compiler (`GCC 7+`, `Clang 6+`, or `MSVC 2019+`)
- `CMake 3.14+`
- `Ninja` or `Make`

### Building the Workspace

```bash
# Clone repository
git clone https://github.com/your-username/NanoExchange.git
cd NanoExchange

# Generate CMake build files
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release

# Build all targets (app, tests, benchmark)
cmake --build build --config Release
```

### Running Executables

#### 1. Interactive CLI Exchange Application
```bash
./build/nano_exchange_app
```
*Features interactive manual order entry, real-time depth visualization, order cancels/modifies, live simulation, and statistics reporting.*

#### 2. Unit Test Suite
```bash
./build/nano_exchange_test
```
*Executes 9 comprehensive test suites validating order book state invariants, matching correctness, IOC/FOK handling, memory pool stability, and statistics engine metrics.*

#### 3. High Performance Microbenchmark
```bash
./build/nano_exchange_benchmark
```
*Runs microbenchmarks over 1,250,000 operations, outputting nanosecond latency percentiles and orders/sec throughput.*

---

## 📁 Repository Directory Structure

```
NanoExchange/
├── include/
│   ├── Order.h             # Order definitions, Side, OrderType, OrderStatus
│   ├── Trade.h             # Trade execution record representation
│   ├── ExecutionReport.h   # Client notification reports
│   ├── MemoryPool.h        # Low-latency pre-allocated block pool allocator
│   ├── OrderBook.h         # Price-Time Priority limit order book data structure
│   ├── MatchingEngine.h    # Core matching execution engine
│   ├── OrderManager.h      # Order routing, validation, ID generation
│   ├── Statistics.h        # Nanosecond latency tracker & metrics engine
│   ├── Logger.h            # Thread-safe fast logger
│   └── MarketSimulator.h   # Multi-threaded market flow generator
├── src/
│   ├── Order.cpp
│   ├── Trade.cpp
│   ├── ExecutionReport.cpp
│   ├── OrderBook.cpp
│   ├── MatchingEngine.cpp
│   ├── OrderManager.cpp
│   ├── Statistics.cpp
│   ├── Logger.cpp
│   ├── MarketSimulator.cpp
│   └── main.cpp            # Interactive CLI main application
├── tests/
│   └── test_main.cpp       # Unit test suite runner
├── benchmark/
│   └── benchmark_main.cpp  # Microbenchmarking framework
├── data/
│   └── statistics_report.csv
├── docs/
│   └── Doxyfile            # Doxygen configuration
├── .github/
│   └── workflows/ci.yml   # GitHub Actions CI pipeline
├── CMakeLists.txt
└── README.md
```

---

## 🎯 Quant & HFT Interview Preparation Notes

### Key Technical Questions & Answers Demonstrated in NanoExchange

#### Q1: Why use a `std::list` inside each price level instead of `std::vector`?
> **Answer**: `std::list` provides $O(1)$ insertion at the back and $O(1)$ erasure anywhere in the list given an iterator (`orderIndex_[id].listIt`). Erasure in a `std::vector` takes $O(N)$ due to element shifting, which creates unacceptable tail latency spikes during order cancellations.

#### Q2: How does NanoExchange eliminate dynamic memory allocation latency during peak activity?
> **Answer**: standard `new` and `malloc` invoke kernel memory locks or heap management algorithms that cause OS latency jitter. NanoExchange implements `MemoryPool<Order>`, pre-allocating contiguous object blocks. Allocations and deallocations simply update a free-list pointer in $O(1)$ time with zero system call overhead.

#### Q3: What happens to order priority when modifying price vs. quantity?
> **Answer**: In financial market microstructure (e.g. LSE, NASDAQ rules), reducing quantity at the same price preserves the order's original place in the FIFO queue. Any price change or quantity increase forfeits queue priority, requiring a cancel-and-reinsert operation. NanoExchange enforces this exact logic in `OrderBook::modifyOrder`.

---

## 📜 License
This project is released under the [MIT License](LICENSE).
