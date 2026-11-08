/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Serializer
*/

#ifndef SERIALIZER_HPP_
#define SERIALIZER_HPP_

#include <bit>
#include <concepts>
#include <cstdint>
#include <span>
#include <vector>

namespace rengine {
    template <typename T>
    concept Serializable = std::unsigned_integral<T> || std::same_as<T, float>;

    class ByteWriter
    {
    public:
        template <Serializable T>
        ByteWriter &write(T value)
        {
            if constexpr (std::same_as<T, float>) {
                return write(std::bit_cast<std::uint32_t>(value));
            } else {
                for (std::size_t i = 0; i < sizeof(T); ++i)
                    _data.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
                return *this;
            }
        }

        std::size_t size() const { return _data.size(); }
        std::vector<std::uint8_t> const &data() const { return _data; }
        std::vector<std::uint8_t> take() { return std::move(_data); }

    private:
        std::vector<std::uint8_t> _data;
    };

    class ByteReader
    {
    public:
        explicit ByteReader(std::span<const std::uint8_t> data) :
            _data(data)
        {}

        template <Serializable T>
        bool read(T &out)
        {
            if constexpr (std::same_as<T, float>) {
                std::uint32_t bits = 0;
                if (!read(bits))
                    return false;
                out = std::bit_cast<float>(bits);
                return true;
            } else {
                if (remaining() < sizeof(T))
                    return false;
                T value = 0;
                for (std::size_t i = 0; i < sizeof(T); ++i)
                    value |= static_cast<T>(static_cast<T>(_data[_pos + i]) << (8 * i));
                _pos += sizeof(T);
                out = value;
                return true;
            }
        }

        std::size_t remaining() const { return _data.size() - _pos; }

    private:
        std::span<const std::uint8_t> _data;
        std::size_t _pos = 0;
    };
}

#endif /* !SERIALIZER_HPP_ */
