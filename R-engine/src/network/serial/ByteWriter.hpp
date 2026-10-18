/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ByteWriter
*/

#ifndef BYTEWRITER_HPP_
#define BYTEWRITER_HPP_

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <vector>
#include "Archive.hpp"

namespace rengine::net
{
    // Appends values to a byte buffer in network byte order (big-endian).
    // Never copies a struct as-is: padding and endianness differ between
    // compilers and platforms. Floats are sent as their IEEE-754 bits.
    class ByteWriter
    {
    public:
        static constexpr bool isReading = false;

        explicit ByteWriter(std::vector<std::uint8_t> &out) : _out(out) {}

        std::size_t size() const { return _out.size(); }

        template <class T>
        bool operator()(T const &value)
        {
            write(value);
            return true;
        }

        // String: u8 length then bytes. Longer strings are cut to `maxLength`.
        bool string(std::string const &value, std::size_t maxLength = 255)
        {
            std::size_t const length = std::min({value.size(), maxLength, std::size_t{255}});
            write(static_cast<std::uint8_t>(length));
            _out.insert(_out.end(), value.begin(), value.begin() + static_cast<std::ptrdiff_t>(length));
            return true;
        }

        // Vector: u16 count then elements. At most `maxCount` are written.
        template <class T>
        bool vector(std::vector<T> const &values, std::size_t maxCount)
        {
            std::size_t const count = std::min({values.size(), maxCount, std::size_t{65535}});
            write(static_cast<std::uint16_t>(count));
            for (std::size_t i = 0; i < count; ++i)
                write(values[i]);
            return true;
        }

        // Fixed point on 16 bits: value * scale, rounded and clamped to i16.
        // Example: positions with scale 4 have a 1/4 pixel precision, ±8191 px.
        bool fixed16(float const &value, float scale)
        {
            float const scaled = std::round(value * scale);
            float const clamped = std::fmax(-32768.f, std::fmin(32767.f, std::isnan(scaled) ? 0.f : scaled));
            write(static_cast<std::int16_t>(clamped));
            return true;
        }

        void bytes(std::span<const std::uint8_t> data) { _out.insert(_out.end(), data.begin(), data.end()); }

    private:
        std::vector<std::uint8_t> &_out;

        void write(bool value) { _out.push_back(value ? 1 : 0); }

        void write(float value) { write(std::bit_cast<std::uint32_t>(value)); }

        void write(double value) { write(std::bit_cast<std::uint64_t>(value)); }

        template <std::integral T>
        void write(T value)
        {
            using U = std::make_unsigned_t<T>;
            U const bits = static_cast<U>(value);
            for (int shift = (static_cast<int>(sizeof(T)) - 1) * 8; shift >= 0; shift -= 8)
                _out.push_back(static_cast<std::uint8_t>(bits >> shift));
        }

        template <class T>
            requires std::is_enum_v<T>
        void write(T value) { write(static_cast<std::underlying_type_t<T>>(value)); }

        void write(std::string const &value) { string(value); }

        template <class T>
        void write(std::vector<T> const &values) { vector(values, 65535); }

        template <class T, std::size_t N>
        void write(std::array<T, N> const &values)
        {
            for (auto const &value : values)
                write(value);
        }

        template <class T>
            requires MemberSerializable<T, ByteWriter>
        void write(T const &value)
        {
            // serialize() is shared with reading, hence non-const; writing never modifies.
            const_cast<T &>(value).serialize(*this);
        }
    };
}

#endif /* !BYTEWRITER_HPP_ */
