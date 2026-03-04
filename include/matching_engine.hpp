#pragma once

#include "order_book.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <random>
#include <thread>
#include <vector>

namespace lob
{
    // This wrapper exists mainly to keep main.cpp clean:
    // - main creates engine, calls run_simulation()
    // - the engine owns threads + config
    //
    // It’s also an easy place to put constexpr defaults + a small benchmark.
    template <PriceType PriceT>
    class MatchingEngine
    {
    public:
        using book_type = OrderBook<PriceT>;
        using order_type = Order<PriceT>;
        using id_type = typename order_type::id_type;

        struct Config
        {
            // constexpr defaults (nice for "compile-time config" item)
            static constexpr std::size_t kDefaultThreads = 4;
            static constexpr std::size_t kDefaultOrdersPerThread = 50'000;

            std::size_t num_threads = kDefaultThreads;
            std::size_t orders_per_thread = kDefaultOrdersPerThread;

            PriceT min_price = static_cast<PriceT>(90);
            PriceT max_price = static_cast<PriceT>(110);
            std::uint64_t min_qty = 1;
            std::uint64_t max_qty = 100;
        };

        explicit MatchingEngine(Config cfg = {})
            : cfg_(cfg)
        {
        }

        // Not copyable (threads + atomics make copying confusing)
        MatchingEngine(const MatchingEngine&) = delete;
        MatchingEngine& operator=(const MatchingEngine&) = delete;

        ~MatchingEngine() = default;

        book_type& book() noexcept { return book_; }
        const book_type& book() const noexcept { return book_; }

        // Simple simulation:
        // - spawn N threads
        // - each thread submits random orders
        // - optionally call match periodically
        //
        // Returns elapsed time (so main can print "benchmark-ish" results)
        std::chrono::nanoseconds run_simulation(bool do_matching = true)
        {
            using clock = std::chrono::steady_clock;

            next_id_.store(1, std::memory_order_relaxed);

            const auto start = clock::now();

            std::vector<std::thread> threads;
            threads.reserve(cfg_.num_threads);

            for (std::size_t t = 0; t < cfg_.num_threads; ++t)
            {
                threads.emplace_back([this, t, do_matching]()
                {
                    worker(t, do_matching);
                });
            }

            for (auto& th : threads)
            {
                th.join();
            }

            const auto end = clock::now();
            return std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        }

    private:
        void worker(std::size_t thread_index, bool do_matching)
        {
            // Thread-local RNG so threads don’t fight over shared state
            std::mt19937_64 rng(static_cast<std::uint64_t>(
                0xC0FFEEULL + 101ULL * thread_index));

            std::uniform_int_distribution<int> side_dist(0, 1);
            std::uniform_int_distribution<std::uint64_t> qty_dist(cfg_.min_qty, cfg_.max_qty);

            // For price: if PriceT is integral, this is fine.
            // If PriceT is floating, also fine for a toy sim.
            // I’m keeping it simple to focus on C++ features.
            std::uniform_int_distribution<long long> px_dist(
                static_cast<long long>(cfg_.min_price),
                static_cast<long long>(cfg_.max_price));

            for (std::size_t i = 0; i < cfg_.orders_per_thread; ++i)
            {
                const Side side = (side_dist(rng) == 0) ? Side::Buy : Side::Sell;
                const auto px = static_cast<PriceT>(px_dist(rng));
                const auto qty = qty_dist(rng);

                const id_type id = next_id_.fetch_add(1, std::memory_order_relaxed);

                order_type o{id, side, px, qty};

                // optional: tag some orders to show unique_ptr ownership works
                if ((i % 10'000) == 0)
                {
                    o.set_tag("thread=" + std::to_string(thread_index));
                }

                book_.add_order(std::move(o));

                // Occasionally match to keep the book from growing forever
                if (do_matching && (i % 1024 == 0))
                {
                    (void)book_.match();
                }
            }

            if (do_matching)
            {
                (void)book_.match();
            }
        }

        Config cfg_{};
        book_type book_{};

        std::atomic<id_type> next_id_{1};
    };
}