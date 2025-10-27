cmake_minimum_required(VERSION 3.5)
project(HFT_OrderMatchingEngine VERSION 1.0.0 LANGUAGES CXX)

# Set C++11 standard (compatible with older compilers)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler-specific options
if(MSVC)
    # MSVC flags for maximum performance
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /Ob2 /DNDEBUG /GL")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/LTCG")
    add_compile_options(/W4)
else()
    # GCC/Clang flags for maximum performance
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
    add_compile_options(-Wall -Wextra -Wpedantic)
    # Add threading support
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
endif()

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
    src/Order.cpp
    src/OrderBook.cpp
    src/MatchingEngine.cpp
    src/LockFreeQueue.cpp
    src/NetworkHandler.cpp
    src/MarketDataFeed.cpp
    src/PerformanceMonitor.cpp
)

# Create the executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries (Windows specific)
if(WIN32)
    target_link_libraries(${PROJECT_NAME} ws2_32 wsock32)
endif()

# Enable testing
enable_testing()

# Benchmark executable
add_executable(benchmark
    src/benchmark.cpp
    src/Order.cpp
    src/OrderBook.cpp
    src/MatchingEngine.cpp
    src/LockFreeQueue.cpp
    src/PerformanceMonitor.cpp
)

if(WIN32)
    target_link_libraries(benchmark ws2_32 wsock32)
endif()

# Test executable
add_executable(tests
    tests/test_order_book.cpp
    src/Order.cpp
    src/OrderBook.cpp
    src/MatchingEngine.cpp
)

add_test(NAME unit_tests COMMAND tests)
