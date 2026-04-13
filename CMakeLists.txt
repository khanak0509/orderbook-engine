cmake_minimum_required(VERSION 3.20)
project(orderbook_engine LANGUAGES CXX)

set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(orderbook_core
    src/orderbook.cpp
    src/pool.cpp
    src/matcher.cpp
    src/symbol_registry.cpp
)

target_include_directories(orderbook_core PUBLIC include)

add_executable(orderbook_app src/main.cpp)
target_link_libraries(orderbook_app PRIVATE orderbook_core)

add_executable(orderbook_fuzz src/fuzz.cpp)
target_link_libraries(orderbook_fuzz PRIVATE orderbook_core)

find_package(benchmark QUIET)
if(benchmark_FOUND)
    add_executable(orderbook_bench bench/bench.cpp)
    target_link_libraries(orderbook_bench PRIVATE orderbook_core benchmark::benchmark)
else()
    message(STATUS "Google Benchmark not found. Skipping orderbook_bench target.")
endif()
