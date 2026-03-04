#include "matching_engine.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>

namespace
{
    double ns_to_ms(std::chrono::nanoseconds ns)
    {
        return static_cast<double>(ns.count()) / 1'000'000.0;
    }

    double ns_to_s(std::chrono::nanoseconds ns)
    {
        return static_cast<double>(ns.count()) / 1'000'000'000.0;
    }
}

int main()
{
    using PriceT = int;

    lob::MatchingEngine<PriceT>::Config cfg;
    cfg.num_threads = 4;
    cfg.orders_per_thread = 100'000;
    cfg.min_price = 95;
    cfg.max_price = 105;
    cfg.min_qty = 1;
    cfg.max_qty = 50;

    lob::MatchingEngine<PriceT> engine(cfg);

    const auto elapsed = engine.run_simulation(true);

    const std::size_t total_orders = cfg.num_threads * cfg.orders_per_thread;
    const double seconds = ns_to_s(elapsed);
    const double throughput = seconds > 0.0 ? (static_cast<double>(total_orders) / seconds) : 0.0;

    std::cout << "Benchmark results\n";
    std::cout << "Threads: " << cfg.num_threads << "\n";
    std::cout << "Total orders: " << total_orders << "\n";
    std::cout << "Elapsed: " << std::fixed << std::setprecision(3) << ns_to_ms(elapsed) << " ms\n";
    std::cout << "Throughput: " << std::fixed << std::setprecision(2) << throughput << " orders/sec\n\n";

    std::cout << "Final book snapshot:\n";
    std::cout << engine.book() << "\n";

    return 0;
}