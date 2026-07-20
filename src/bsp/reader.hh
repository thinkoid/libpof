// -*- mode: c++; -*-

#pragma once

// A bounded, little-endian cursor over a POF BSP blob. Field reads advance the
// cursor and throw parse_error on overrun; the tree walk seeks by absolute
// offset. The invariant m_pos <= m_data.size() is established by seek() and
// preserved by take(), so take()'s bounds check cannot underflow.

#include <geometry/vec3d.hh>

#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>

namespace pof::bsp {

struct parse_error : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

class reader
{
public:
    explicit reader(std::span< const std::byte > data, std::size_t pos = 0)
        : m_data(data)
    {
        seek(pos);
    }

    std::size_t tell() const noexcept { return m_pos; }
    bool at_end() const noexcept { return m_pos == m_data.size(); }

    void seek(std::size_t pos)
    {
        if (pos > m_data.size())
            throw parse_error("bsp: seek past end");

        m_pos = pos;
    }

    std::uint8_t u8() { return std::to_integer< std::uint8_t >(take(1)[0]); }
    std::uint16_t u16() { return assemble< std::uint16_t >(take(2)); }
    std::uint32_t u32() { return assemble< std::uint32_t >(take(4)); }

    std::int32_t i32() { return std::bit_cast< std::int32_t >(u32()); }

    float f32()
    {
        static_assert(sizeof(float) == sizeof(std::uint32_t));
        static_assert(std::numeric_limits< float >::is_iec559);
        return std::bit_cast< float >(u32());
    }

    geom::vec_t vec3() { return { f32(), f32(), f32() }; }

private:
    std::span< const std::byte > take(std::size_t n)
    {
        if (n > m_data.size() - m_pos)
            throw parse_error("bsp: read past end");

        const auto result = m_data.subspan(m_pos, n);
        m_pos += n;
        return result;
    }

    template< std::unsigned_integral T >
    static T assemble(std::span< const std::byte > bytes)
    {
        T value{};

        for (std::size_t i = 0; i < sizeof(T); ++i) {
            const auto b = std::to_integer< std::uint8_t >(bytes[i]);
            value |= static_cast< T >(b) << (8 * i);
        }

        return value;
    }

    std::span< const std::byte > m_data;
    std::size_t m_pos{};
};

} // namespace pof::bsp
