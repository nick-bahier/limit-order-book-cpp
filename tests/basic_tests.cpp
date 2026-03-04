#include "order_book.hpp"

#include <cassert>
#include <iostream>

int main()
{
    using PriceT = int;
    lob::OrderBook<PriceT> ob;

    // Basic add + match test
    {
        ob.add_order(lob::Order<PriceT>{1, lob::Side::Buy, 100, 10});
        ob.add_order(lob::Order<PriceT>{2, lob::Side::Sell, 99, 4});

        const auto trades = ob.match();

        // One trade should happen (prices cross: 100 >= 99)
        assert(!trades.empty());
        assert(trades[0].buy_id == 1);
        assert(trades[0].sell_id == 2);
        assert(trades[0].qty == 4);

        // Remaining buy qty should be 6 at price 100
        const auto snap = ob.snapshot(5);
        assert(!snap.bids.empty());
        assert(snap.bids[0].price == 100);
        assert(snap.bids[0].total_qty == 6);
    }

    // Cancel test
    {
        ob.add_order(lob::Order<PriceT>{3, lob::Side::Sell, 105, 7});

        bool canceled = ob.cancel(3);
        assert(canceled);

        // After cancel, that order should not appear
        const auto snap = ob.snapshot(10);

        // asks might still exist from earlier, but the 105 level should not
        bool found_105 = false;
        for (const auto& lvl : snap.asks)
        {
            if (lvl.price == 105)
            {
                found_105 = true;
                break;
            }
        }
        assert(!found_105);
    }

    std::cout << "All basic tests passed\n";
    return 0;
}