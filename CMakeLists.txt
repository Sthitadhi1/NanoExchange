cmake_minimum_required(VERSION 3.14)
project(NanoExchange VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimization Flags
if(MSVC)
    add_compile_options(/O2 /W4 /permissive-)
else()
    add_compile_options(-O3 -march=native -Wall -Wextra -pedantic)
endif()

# Include Directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source Files
set(CORE_SOURCES
    src/Order.cpp
    src/Trade.cpp
    src/ExecutionReport.cpp
    src/OrderBook.cpp
    src/MatchingEngine.cpp
    src/OrderManager.cpp
    src/Statistics.cpp
    src/Logger.cpp
    src/MarketSimulator.cpp
)

# 1. Main Application Executable
add_executable(nano_exchange_app src/main.cpp ${CORE_SOURCES})

# 2. Unit Test Executable
add_executable(nano_exchange_test tests/test_main.cpp ${CORE_SOURCES})

# 3. Benchmark Executable
add_executable(nano_exchange_benchmark benchmark/benchmark_main.cpp ${CORE_SOURCES})

# CTest Setup
enable_testing()
add_test(NAME NanoExchangeUnitTest COMMAND nano_exchange_test)

# Ensure data output directory exists
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/data)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/logs)
