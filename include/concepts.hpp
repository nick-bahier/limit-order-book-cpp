#pragma once

#include <concepts>
#include <type_traits>

namespace lob
{
    // I’m using a small concept here because the lectures emphasized that
    // templates should fail early and clearly (compile-time constraints)
    //
    // For a "price type", I mainly need:
    // - ordering comparisons (for std::map keys)
    // - a type that behaves like a value (copyable)
    //
    // If you want to restrict more (like arithmetic only), we can add that too
    template <typename T>
    concept PriceType =
        std::totally_ordered<T> &&
        std::copyable<T> &&
        std::is_nothrow_copy_constructible_v<T>;

    // Quantity is usually integral in toy sims, but we keep it generic
    template <typename T>
    concept QuantityType =
        std::integral<T> &&
        std::is_nothrow_copy_constructible_v<T>;
}