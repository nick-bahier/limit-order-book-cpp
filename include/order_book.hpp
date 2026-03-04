#pragma once

#include "concepts.hpp"
#include "order.hpp"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <iosfwd>
#include <ostream>
#include <map>
#include <optional>
#include <shared_mutex>
#include <string>
#include <utility>
#include <vector>

namespace lob
{
    // A small "trade" record is useful for debugging and for a quick benchmark.
    template <typename PriceT>
    struct Trade
    {
        typename Order<PriceT>::id_type buy_id{};
        typename Order<PriceT>::id_type sell_id{};
        PriceT price{};
        std::uint64_t qty{};
    };

    // OrderBook is templated so PriceType can be int, double, fixed-point, etc
    // The lecture on template compilation: if something isn't used, it won't compile,
    // but I still constrain PriceT to keep errors clean
    template <PriceType PriceT>
    class OrderBook
    {
    public:
        using price_type = PriceT;
        using order_type = Order<PriceT>;
        using id_type = typename order_type::id_type;

        // Just a few constexpr config values (fits the "constexpr config" item)
        static constexpr std::size_t kMaxTradesPerMatch = 1'000;

        OrderBook() = default;

        OrderBook(const OrderBook&) = delete;
        OrderBook& operator=(const OrderBook&) = delete;

        OrderBook(OrderBook&&) = delete;
        OrderBook& operator=(OrderBook&&) = delete;

        ~OrderBook() = default;

        // Public API:
        // - add_order: writers take exclusive lock (unique_lock)
        // - snapshot / print: readers take shared lock (shared_lock)
        //
        // RAII: locks are scoped, no manual lock/unlock calls
        void add_order(order_type order)
        {
            std::unique_lock lock(mutex_);

            auto& book = (order.side() == Side::Buy) ? bids_ : asks_;
            book[order.price()].push_back(std::move(order));
        }

        // In a class project, cancel can be simplified.
        // This does a linear scan, which is fine for correctness + learning focus.
        bool cancel(id_type id)
        {
            std::unique_lock lock(mutex_);
            return cancel_in_book(bids_, id) || cancel_in_book(asks_, id);
        }

        // Match as much as possible, returning a list of trades
        // I return trades for debugging/benchmarking
        std::vector<Trade<PriceT>> match()
        {
            std::unique_lock lock(mutex_);

            std::vector<Trade<PriceT>> trades;
            trades.reserve(64);

            // Highest bid meets lowest ask
            while (!bids_.empty() && !asks_.empty())
            {
                auto best_bid_it = std::prev(bids_.end()); // max key
                auto best_ask_it = asks_.begin();          // min key

                const auto& bid_px = best_bid_it->first;
                const auto& ask_px = best_ask_it->first;

                if (bid_px < ask_px)
                {
                    break; // no crossing prices
                }

                auto& bid_q = best_bid_it->second;
                auto& ask_q = best_ask_it->second;

                // Match front-of-queue orders first to simulate time priority
                // (simple "price-time priority" idea)
                auto& buy = bid_q.front();
                auto& sell = ask_q.front();

                const std::uint64_t qty = std::min(buy.qty(), sell.qty());

                // Use the ask price as the trade price (common convention in simple sims)
                trades.push_back(Trade<PriceT>{
                    .buy_id = buy.id(),
                    .sell_id = sell.id(),
                    .price = ask_px,
                    .qty = qty
                });

                buy.reduce(qty);
                sell.reduce(qty);

                if (buy.is_filled())
                {
                    bid_q.pop_front();
                }
                if (sell.is_filled())
                {
                    ask_q.pop_front();
                }

                // Clean empty price levels
                if (bid_q.empty())
                {
                    bids_.erase(best_bid_it);
                }
                if (ask_q.empty())
                {
                    asks_.erase(best_ask_it);
                }

                if (trades.size() >= kMaxTradesPerMatch)
                {
                    break;
                }
            }

            return trades;
        }

        // Snapshot is a "reader" operation: shared lock
        // This lets multiple readers run concurrently
        struct SnapshotLevel
        {
            PriceT price{};
            std::uint64_t total_qty{};
            std::size_t order_count{};
        };

        struct Snapshot
        {
            std::vector<SnapshotLevel> bids;
            std::vector<SnapshotLevel> asks;
        };

        Snapshot snapshot(std::size_t max_levels = 10) const
        {
            std::shared_lock lock(mutex_);

            Snapshot s;
            s.bids.reserve(max_levels);
            s.asks.reserve(max_levels);

            // bids: iterate from high to low
            for (auto it = bids_.rbegin(); it != bids_.rend() && s.bids.size() < max_levels; ++it)
            {
                s.bids.push_back(level_to_snapshot(it->first, it->second));
            }

            // asks: iterate low to high
            for (auto it = asks_.begin(); it != asks_.end() && s.asks.size() < max_levels; ++it)
            {
                s.asks.push_back(level_to_snapshot(it->first, it->second));
            }

            return s;
        }

        // Pretty print using operator<< on Snapshot
        // This keeps the class API clean and makes grading easier
        friend std::ostream& operator<<(std::ostream& os, const OrderBook& ob)
        {
            const auto snap = ob.snapshot(10);

            os << "=== OrderBook Snapshot ===\n";
            os << "Asks (low -> high):\n";
            for (const auto& lvl : snap.asks)
            {
                os << "  px=" << lvl.price
                   << " qty=" << lvl.total_qty
                   << " orders=" << lvl.order_count << "\n";
            }

            os << "Bids (high -> low):\n";
            for (const auto& lvl : snap.bids)
            {
                os << "  px=" << lvl.price
                   << " qty=" << lvl.total_qty
                   << " orders=" << lvl.order_count << "\n";
            }

            return os;
        }

    private:
        using Queue = std::deque<order_type>;
        using BookSide = std::map<PriceT, Queue>;

        static SnapshotLevel level_to_snapshot(const PriceT& px, const Queue& q)
        {
            std::uint64_t total = 0;
            for (const auto& o : q)
            {
                total += o.qty();
            }

            return SnapshotLevel{
                .price = px,
                .total_qty = total,
                .order_count = q.size()
            };
        }

        static bool cancel_in_book(BookSide& side, id_type id)
        {
            for (auto it = side.begin(); it != side.end(); ++it)
            {
                auto& q = it->second;

                auto pos = std::find_if(q.begin(), q.end(),
                    [&](const order_type& o) { return o.id() == id; });

                if (pos != q.end())
                {
                    q.erase(pos);

                    if (q.empty())
                    {
                        side.erase(it);
                    }
                    return true;
                }
            }
            return false;
        }

        // shared_mutex lets me show shared_lock for reads + unique_lock for writes
        mutable std::shared_mutex mutex_;

        // bids_: key = price, higher is better
        // asks_: key = price, lower is better
        BookSide bids_;
        BookSide asks_;
    };
}