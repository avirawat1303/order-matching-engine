# Order Matching Engine (C++)

A simplified, high-performance order matching engine simulation written in modern C++ (C++17).  
It demonstrates an order book, price-time priority matching, and multi-threaded producers + matcher to simulate concurrent order flow.

## Features

- Price-time priority matching for BUY and SELL orders.
- Thread-safe order book with `std::mutex` and `std::condition_variable`.
- Multithreaded producers submitting orders concurrently.
- Simple, extendable architecture (add cancellation, persistence, network API).
- Uses STL containers (`map`, `deque`, etc.) and RAII.

## Build (Linux / macOS / WSL)

```bash
git clone <your-repo-url>
cd order-matching-engine
mkdir build && cd build
cmake ..
make
./order_matching
```
