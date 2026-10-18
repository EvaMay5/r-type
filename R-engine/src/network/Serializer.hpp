/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Serializer
*/

#ifndef SERIALIZER_HPP_
    #define SERIALIZER_HPP_

#include <bit>
#include <cstdint>
#include <span>
#include <vector>

namespace rengine
{
    // Writes values in network byte order (big-endian), so a packet reads the
    // same on every machine whatever its own endianness.
    class PacketWriter
    {
    public:
        PacketWriter &u8(std::uint8_t value)
        {
            _data.push_back(value);
            return *this;
        }
        PacketWriter &u16(std::uint16_t value)
        {
            u8(static_cast<std::uint8_t>(value >> 8));
            return u8(static_cast<std::uint8_t>(value));
        }
        PacketWriter &u32(std::uint32_t value)
        {
            u16(static_cast<std::uint16_t>(value >> 16));
            return u16(static_cast<std::uint16_t>(value));
        }
        // IEEE 754 single precision, sent as its bit pattern.
        PacketWriter &f32(float value) { return u32(std::bit_cast<std::uint32_t>(value)); }

        std::span<const std::uint8_t> bytes() const { return _data; }
        std::size_t size() const { return _data.size(); }

    private:
        std::vector<std::uint8_t> _data;
    };

    // Reads what PacketWriter wrote. Reading past the end does not throw: it
    // returns 0 and marks the reader as failed, so a message can be read field
    // by field and checked once with ok().
    class PacketReader
    {
    public:
        explicit PacketReader(std::span<const std::uint8_t> data) : _data(data) {}

        std::uint8_t u8()
        {
            if (!has(1))
                return 0;
            return _data[_pos++];
        }
        std::uint16_t u16()
        {
            std::uint16_t high = u8();
            return static_cast<std::uint16_t>((high << 8) | u8());
        }
        std::uint32_t u32()
        {
            std::uint32_t high = u16();
            return (high << 16) | u16();
        }
        float f32() { return std::bit_cast<float>(u32()); }

        bool ok() const { return !_failed; }
        std::size_t remaining() const { return _data.size() - _pos; }

    private:
        std::span<const std::uint8_t> _data;
        std::size_t _pos = 0;
        bool _failed = false;

        bool has(std::size_t count)
        {
            if (_failed || remaining() < count)
                _failed = true;
            return !_failed;
        }
    };
}

#endif /* !SERIALIZER_HPP_ */
