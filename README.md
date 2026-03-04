# Multithreaded Limit Order Book (C++)

## Author

Nicolas Bahier  
University of Chicago  
C++ Final Project

## Overview

For my final project I implemented a simplified **limit order book and matching engine simulation** in modern C++. The goal of the project was not just to build a finance-related system, but to demonstrate the main C++ concepts we covered in class such as:

- templates
- move semantics
- RAII
- smart pointers
- multithreading
- synchronization with mutexes
- operator overloading
- compile-time configuration

A **limit order book** stores buy and sell orders at different price levels.  
A **matching engine** continuously checks whether the best buy price is greater than or equal to the best sell price and executes trades when prices cross.

This project simulates that behavior and also allows multiple threads to submit orders concurrently.

---

## Project Structure

```
FINAL_CPP_PROJECT
│
├── include/
│   ├── concepts.hpp
│   ├── order.hpp
│   ├── order_book.hpp
│   └── matching_engine.hpp
│
├── src/
│   ├── main.cpp
│   ├── order_book.cpp
│   └── matching_engine.cpp
│
├── tests/
│   └── basic_tests.cpp
│
├── benchmark/
│   └── benchmark.cpp
│
├── CMakeLists.txt
└── README.md
```

### include/

Contains header files defining the main classes.

**Order**
- Represents a buy or sell order
- Implemented as **move-only** to demonstrate move semantics
- Uses `std::unique_ptr` for optional metadata

**OrderBook**
- Stores bids and asks using `std::map`
- Maintains price-time priority using queues
- Uses `std::shared_mutex` to allow concurrent reads and exclusive writes

**MatchingEngine**
- Runs a simulation with multiple threads submitting orders
- Uses random generation for prices and quantities
- Measures performance using `std::chrono`

---

## Key C++ Concepts Demonstrated

### Templates

The `OrderBook` class is templated on the price type:

```cpp
template <PriceType PriceT>
class OrderBook
```

This allows the book to work with different numeric price types while enforcing constraints through concepts.

---

### Concepts

A small concept ensures that the price type supports ordering:

```cpp
template <typename T>
concept PriceType =
    std::totally_ordered<T> &&
    std::copyable<T>;
```

This prevents invalid template instantiations at compile time.

---

### Move Semantics

Orders are **move-only** to enforce ownership:

```cpp
Order(const Order&) = delete;
Order& operator=(const Order&) = delete;

Order(Order&&) noexcept = default;
Order& operator=(Order&&) noexcept = default;
```

Orders are moved into the order book rather than copied.

---

### RAII

Resource management follows RAII principles:

- `std::unique_ptr` manages dynamic resources
- `std::unique_lock` and `std::shared_lock` manage mutex locking
- locks automatically release when leaving scope

Example:

```cpp
std::unique_lock lock(mutex_);
```

---

### Multithreading

The simulation spawns multiple worker threads that submit orders concurrently:

```cpp
std::thread worker(...)
```

Synchronization is handled using:

```
std::shared_mutex
```

- **shared_lock** for read operations (snapshots)
- **unique_lock** for write operations (adding orders)

---

### Operator Overloading

The order book supports formatted printing using `operator<<`:

```cpp
std::ostream& operator<<(std::ostream& os, const OrderBook& ob)
```

This makes debugging and visualization easier.

---

### Benchmarking

A simple benchmark uses `std::chrono` to measure simulation runtime and calculate throughput:

```
orders / second
```

This allows comparison between single-threaded and multithreaded execution.

---

## Building the Project

This project uses **CMake**.

From the project directory:

```bash
rm -rf cmake-build-debug
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug
```

---

## Running

Run the simulation:

```bash
./cmake-build-debug/final_cpp_project
```

Run tests:

```bash
./cmake-build-debug/order_book_tests
```

Run the benchmark:

```bash
./cmake-build-debug/order_book_benchmark
```

---

## Example Output

```
Multithreaded run finished
Threads: 4
Orders per thread: 50000
Elapsed time: 132 ms

OrderBook Snapshot
Asks (low -> high)
px=101 qty=34 orders=3

Bids (high -> low)
px=100 qty=72 orders=5
```

---

## What I Learned

Through this project I gained a better understanding of:

- how templates and concepts can enforce type safety
- how move semantics control ownership
- how RAII simplifies resource management
- how to design thread-safe data structures
- how to structure a medium-sized C++ project using headers and source files
- how to build projects with CMake

I also learned that designing concurrent data structures requires careful thinking about which operations need exclusive access and which can safely run concurrently.

---

## Possible Extensions

Some ideas that could improve the system further:

- lock-free order book structures
- latency measurements
- more realistic order types (market orders, cancels)
- better matching policies
- persistent order storage

---

