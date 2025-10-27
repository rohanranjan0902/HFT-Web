# ⚡ Ultra-Low Latency Order Matching Engine (HFT-Grade)

A high-performance C++20 Order Matching Engine designed to simulate how financial exchanges (NYSE, NASDAQ) handle millions of buy/sell orders per second with microsecond-level latency.

## 🌐 Live Web Demo (Vercel)

A minimal, client-side order book UI is provided in `web/` and deployable to Vercel.
- Local dev: `cd web && npm install && npm run dev`
- Build: `npm run build`
- Deploy to Vercel: push to GitHub and import the repo in Vercel (root is a monorepo; Vercel auto-detects `web/` via `vercel.json`).

Notes:
- The web demo runs a simplified JS order book for accessibility. You can later integrate the real C++ engine via WebAssembly or an external API.
- COOP/COEP headers are pre-configured in `vercel.json` to enable future WASM+threads.

## 🚀 Features

### Core Engine
- **Multi-threaded Architecture**: Lock-free queues and NUMA-aware design
- **Price-Time Priority**: Standard exchange matching algorithm
- **Order Types**: Market, Limit, Cancel orders
- **Real-time Performance**: Millions of operations per second
- **Memory Optimized**: Cache-line alignment, custom allocators

### Performance Monitoring
- **Latency Tracking**: P50, P95, P99, P99.9 percentiles
- **Throughput Metrics**: Orders/sec, Trades/sec
- **Real-time Statistics**: Live performance monitoring
- **Benchmarking Suite**: Comprehensive performance testing

### Advanced Features
- **Lock-Free Data Structures**: LMAX Disruptor-inspired queues
- **Order Book Management**: Efficient price-level aggregation
- **Multi-Symbol Support**: Handle multiple trading instruments
- **Trade Callbacks**: Real-time trade and order notifications

## 📊 Performance Targets

- **Latency**: < 10 microseconds (P99)
- **Throughput**: > 1 million orders/second
- **Memory**: Cache-friendly, minimal allocations
- **Scalability**: Multi-core, NUMA-aware

## 🛠️ Tech Stack

- **Language**: C++20 (constexpr, concepts, ranges)
- **Build System**: CMake 3.20+
- **Concurrency**: std::atomic, lock-free algorithms
- **Threading**: Worker threads with CPU pinning support
- **Memory**: Aligned allocations, false-sharing prevention

## 📋 Prerequisites

### Windows (Recommended Setup)
```powershell
# Install Visual Studio 2022 with C++ workload
# Or install Visual Studio Build Tools 2022

# Install CMake
winget install Kitware.CMake

# Install Git (if not already installed)
winget install Git.Git
```

### Linux/WSL
```bash
# Ubuntu/Debian
sudo apt update
sudo apt install build-essential cmake git

# GCC 11+ or Clang 12+ required for C++20 support
sudo apt install gcc-11 g++-11
```

## 🏗️ Building the Project

### Using VS Code (Recommended)

1. **Open in VS Code**:
   ```powershell
   cd C:\Users\ranjan\Desktop\HFT-OrderMatchingEngine
   code .
   ```

2. **Install Extensions** (VS Code will prompt):
   - C/C++ Extension Pack
   - CMake Tools
   - C++ IntelliSense

3. **Build the Project**:
   - Press `Ctrl+Shift+P`
   - Type "Tasks: Run Task"
   - Select "Build Project"

### Command Line Build

```powershell
# Navigate to project directory
cd C:\Users\ranjan\Desktop\HFT-OrderMatchingEngine

# Configure CMake (Release build for performance)
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build all targets
cmake --build build --config Release --parallel 4
```

## 🎯 Running the Applications

### 1. Main Demo
```powershell
./build/HFT_OrderMatchingEngine.exe
```
**Features**:
- Live trading simulation
- Real-time order book display
- Performance statistics
- Multi-threaded order generation

### 2. Performance Benchmark
```powershell
./build/benchmark.exe
```
**Benchmarks**:
- Throughput testing (1M+ orders)
- Latency measurement (P99.9)
- Matching algorithm performance
- Multi-threading scalability

### 3. Unit Tests
```powershell
./build/tests.exe
```
**Tests**:
- Order creation and management
- Order book operations
- Matching engine functionality
- Performance validation

## 🧪 VS Code Tasks

Access via `Ctrl+Shift+P` → "Tasks: Run Task":

- **Build Project**: Optimized release build
- **Run Main Demo**: Execute trading simulation
- **Run Benchmark**: Performance testing suite
- **Run Tests**: Unit test validation
- **Clean Build**: Clean and rebuild

## 📈 Sample Output

```
🚀 HFT Order Matching Engine Demo
=================================

MatchingEngine started with 4 worker threads

Generating initial market depth...
Executed trade #1000 - AAPL $124.50 x 750

=== Order Book: AAPL ===
Asks (Sell Orders):
  $124.51 x 2500
  $124.52 x 1800
  $124.53 x 3200

Spread: $0.02

Bids (Buy Orders):
  $124.49 x 2100
  $124.48 x 2800
  $124.47 x 1500

Real-time: 125000 orders, 45000 trades, 892341 ops/sec, 8.5μs avg latency

=== Performance Statistics ===
Total Orders: 1000000
Total Trades: 450000
Orders/sec: 1150000
Trades/sec: 380000

--- Latency Statistics (microseconds) ---
Min: 2.1 μs
Avg: 8.7 μs
Max: 45.2 μs
P50: 7.2 μs
P95: 15.8 μs
P99: 28.4 μs
P99.9: 42.1 μs

✅ Simulation completed successfully!
```

## 🔧 Project Structure

```
HFT-OrderMatchingEngine/
├── include/                 # Header files
│   ├── Order.h             # Order class definition
│   ├── OrderBook.h         # Order book with matching logic
│   ├── MatchingEngine.h    # Multi-threaded engine
│   ├── LockFreeQueue.h     # Lock-free data structures
│   └── PerformanceMonitor.h # Latency tracking
├── src/                    # Implementation files
│   ├── main.cpp            # Demo application
│   ├── benchmark.cpp       # Performance benchmarks
│   └── *.cpp              # Class implementations
├── tests/                  # Unit tests
├── web/                    # Next.js web demo (Vercel)
│   └── ...
├── vercel.json             # Vercel monorepo config targeting web/
├── .vscode/               # VS Code configuration
│   ├── tasks.json         # Build tasks
│   ├── launch.json        # Debug configuration
│   └── c_cpp_properties.json # IntelliSense
├── CMakeLists.txt         # Build configuration
└── README.md              # This file
```

## ⚡ Performance Optimization Tips

### For Development
- Use **Release** builds for benchmarking
- Enable compiler optimizations (`-O3`, `-march=native`)
- Profile with tools like `perf` or Visual Studio Profiler

### For Production HFT
- **CPU Affinity**: Pin threads to specific cores
- **Memory**: Use huge pages, custom allocators
- **Networking**: RDMA, kernel bypass (DPDK)
- **OS Tuning**: Disable frequency scaling, reduce jitter

### Example Windows CPU Pinning
```cpp
// Pin worker thread to CPU core 2
SetThreadAffinityMask(GetCurrentThread(), 1ULL << 2);
```

## 🌟 Advanced Extensions

### Phase 2: Networking Layer
- UDP server for order entry
- Multicast market data feeds
- FIX Protocol parser

### Phase 3: Persistence & Risk
- Write-Ahead Log (WAL) for recovery
- Pre-trade risk checks
- Position limits validation

### Phase 4: Market Data
- Real-time Level 1/Level 2 data
- Market replay functionality
- Historical data integration

## 🎓 Learning Resources

This project demonstrates:
- **Low-latency C++**: Memory management, cache optimization
- **Concurrent Programming**: Lock-free algorithms, atomics
- **Financial Systems**: Order books, matching engines
- **Performance Engineering**: Profiling, benchmarking


## 📝 License

This project is for educational and portfolio purposes. Not licensed for commercial trading use.

## 🤝 Contributing

Feel free to submit issues, feature requests, or pull requests!

---

**Built with ❤️ for HFT performance and learning**
