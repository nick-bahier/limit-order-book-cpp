#pragma once

#include <concepts>
#include <type_traits>

namespace lob
{
    template <typename T>
    concept PriceType =
        std::totally_ordered<T> &&
        std::copyable<T> &&
        std::is_nothrow_copy_constructible_v<T>;

    template <typename T>
    concept QuantityType =
        std::integral<T> &&
        std::is_nothrow_copy_constructible_v<T>;
}