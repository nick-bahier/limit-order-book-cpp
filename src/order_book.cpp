#include "order.hpp"

namespace lob
{
    const char* to_string(Side s) noexcept
    {
        switch (s)
        {
            case Side::Buy:  return "Buy";
            case Side::Sell: return "Sell";
            default:         return "Unknown";
        }
    }
}