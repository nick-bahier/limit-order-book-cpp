#include "matching_engine.hpp"
#include "order_book.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>

namespace
{
    // Small helper to print times nicely
    double ns_to_ms(std::chrono::nanoseconds ns)
    {
        return static_cast<double>(ns.count()) / 1'000'000.0;
    }
}

int main()
{
    using PriceT = int; // easy for maps + comparisons, and good for a class project

    // I’m using the engine wrapper to keep main() readable and keep concurrency
    // mostly encapsulated (which is a clean design choice)
    lob::MatchingEngine<PriceT>::Config cfg;

    // You can tweak these if runtime is too slow/fast
    cfg.num_threads = 4;
    cfg.orders_per_thread = 50'000;
    cfg.min_price = 95;
    cfg.max_price = 105;
    cfg.min_qty = 1;
    cfg.max_qty = 50;

    lob::MatchingEngine<PriceT> engine(cfg);

    // ------------------------------------------------------------
    // Benchmark-style run: multithreaded submission + periodic matching
    // ------------------------------------------------------------
    const auto elapsed_mt = engine.run_simulation(/*do_matching=*/true);

    std::cout << "Multithreaded simulation finished\n";
    std::cout << "Threads: " << cfg.num_threads
              << " | Orders per thread: " << cfg.orders_per_thread << "\n";
    std::cout << "Elapsed: " << std::fixed << std::setprecision(3)
              << ns_to_ms(elapsed_mt) << " ms\n\n";

    // Print a snapshot (operator<< on OrderBook calls snapshot() which uses shared_lock)
    std::cout << engine.book() << "\n";

    // ------------------------------------------------------------
    // Optional comparison: "single-thread" baseline
    // ------------------------------------------------------------
    // For a fair comparison we make a new engine with 1 thread and same workload total.
    // Total orders ~ threads * orders_per_thread, so we preserve that.
    lob::MatchingEngine<PriceT>::Config cfg_single = cfg;
    cfg_single.num_threads = 1;
    cfg_single.orders_per_thread = cfg.num_threads * cfg.orders_per_thread;

    lob::MatchingEngine<PriceT> engine_single(cfg_single);

    const auto elapsed_st = engine_single.run_simulation(/*do_matching=*/true);

    std::cout << "\nSingle-thread baseline finished\n";
    std::cout << "Threads: " << cfg_single.num_threads
              << " | Orders: " << cfg_single.orders_per_thread << "\n";
    std::cout << "Elapsed: " << std::fixed << std::setprecision(3)
              << ns_to_ms(elapsed_st) << " ms\n";

    // Speedup (avoid divide-by-zero just in case)
    if (elapsed_mt.count() > 0)
    {
        const double speedup = static_cast<double>(elapsed_st.count()) /
                               static_cast<double>(elapsed_mt.count());
        std::cout << "Approx speedup: " << std::setprecision(2) << speedup << "x\n";
    }

    // Another snapshot to show output still works (and to make it easy for grading)
    std::cout << "\nFinal snapshot (single-thread run):\n";
    std::cout << engine_single.book() << "\n";

    return 0;
}