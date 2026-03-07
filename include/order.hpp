#pragma once

#include <cstdint>
#include <ostream>
#include <memory>
#include <string>
#include <utility>

namespace lob
{
    enum class Side : std::uint8_t
    {
        Buy,
        Sell
    };


    template <typename PriceT>
    class Order final
    {
    public:
        using id_type = std::uint64_t;

        Order(id_type id, Side side, PriceT price, std::uint64_t qty)
            : id_(id), side_(side), price_(std::move(price)), qty_(qty)
        {
        }

        void set_tag(std::string tag)
        {
            tag_ = std::make_unique<std::string>(std::move(tag));
        }

        const std::string* tag() const noexcept
        {
            return tag_ ? tag_.get() : nullptr;
        }

        // Move-only: delete copy operations
        Order(const Order&) = delete;
        Order& operator=(const Order&) = delete;

        // Allow moves
        Order(Order&&) noexcept = default;
        Order& operator=(Order&&) noexcept = default;

        ~Order() = default;

        id_type id() const noexcept { return id_; }
        Side side() const noexcept { return side_; }
        const PriceT& price() const noexcept { return price_; }
        std::uint64_t qty() const noexcept { return qty_; }

        bool is_filled() const noexcept { return qty_ == 0; }

        // Reduce quantity when matched
        void reduce(std::uint64_t amount) noexcept
        {
            // In this toy sim, I assume amount <= qty_
            qty_ -= amount;
        }

    private:
        id_type id_{0};
        Side side_{Side::Buy};
        PriceT price_{};
        std::uint64_t qty_{0};


        std::unique_ptr<std::string> tag_{};
    };

    const char* to_string(Side s) noexcept;

    template <typename PriceT>
    std::ostream& operator<<(std::ostream& os, const Order<PriceT>& o)
    {
        os << "Order{id=" << o.id()
           << ", side=" << to_string(o.side())
           << ", price=" << o.price()
           << ", qty=" << o.qty();

        if (const auto* t = o.tag())
        {
            os << ", tag=" << *t;
        }

        os << "}";
        return os;
    }
}