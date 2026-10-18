/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ByteReader
*/

#ifndef BYTEREADER_HPP_
#define BYTEREADER_HPP_

#include <array>
#include <bit>
#include <cstdint>
#include <span>
#include <string>
#include <vector>
#include "Archive.hpp"
#include "ByteWriter.hpp"

namespace rengine::net
{
    // Reads what ByteWriter wrote, from an untrusted buffer.
    //
    // Every read is bounds-checked: a failed read returns false, leaves the
    // value unspecified and makes every later read fail too (ok() == false).
    // Counts are checked against the bytes left *before* allocating, so a
    // forged count can never make the reader allocate much or read past the end.
    class ByteReader
    {
    public:
        static constexpr bool isReading = true;

        explicit ByteReader(std::span<const std::uint8_t> data) : _data(data) {}

        bool ok() const { return _ok; }
        std::size_t remaining() const { return _ok ? _data.size() - _pos : 0; }
        // True when everything was read without error: messages must use all their bytes.
        bool finished() const { return _ok && _pos == _data.size(); }
        bool fail() { _ok = false; return false; }

        template <class T>
        bool operator()(T &value) { return read(value); }

        // Rejects strings longer than `maxLength` and any byte outside
        // printable ASCII (0x20-0x7E), so names are always safe to display.
        bool string(std::string &value, std::size_t maxLength = 255)
        {
            std::uint8_t length = 0;
            if (!read(length) || length > maxLength || length > remaining())
                return fail();
            value.assign(reinterpret_cast<const char *>(_data.data() + _pos), length);
            _pos += length;
            for (char c : value)
                if (c < 0x20 || c > 0x7E)
                    return fail();
            return true;
        }

        template <class T>
        bool vector(std::vector<T> &values, std::size_t maxCount)
        {
            std::uint16_t count = 0;
            // Every element takes at least one byte.
            if (!read(count) || count > maxCount || count > remaining())
                return fail();
            values.clear();
            values.resize(count);
            for (auto &value : values)
                if (!read(value))
                    return false;
            return true;
        }

        bool fixed16(float &value, float scale)
        {
            std::int16_t raw = 0;
            if (!read(raw))
                return false;
            value = static_cast<float>(raw) / scale;
            return true;
        }

        // Reads `length` raw bytes as a sub-buffer.
        bool bytes(std::size_t length, std::span<const std::uint8_t> &out)
        {
            if (!_ok || length > remaining())
                return fail();
            out = _data.subspan(_pos, length);
            _pos += length;
            return true;
        }

    private:
        std::span<const std::uint8_t> _data;
        std::size_t _pos = 0;
        bool _ok = true;

        bool read(bool &value)
        {
            std::uint8_t raw = 0;
            if (!read(raw) || raw > 1)
                return fail();
            value = raw == 1;
            return true;
        }

        bool read(float &value)
        {
            std::uint32_t bits = 0;
            if (!read(bits))
                return false;
            value = std::bit_cast<float>(bits);
            return true;
        }

        bool read(double &value)
        {
            std::uint64_t bits = 0;
            if (!read(bits))
                return false;
            value = std::bit_cast<double>(bits);
            return true;
        }

        template <std::integral T>
        bool read(T &value)
        {
            if (!_ok || sizeof(T) > _data.size() - _pos)
                return fail();
            std::make_unsigned_t<T> bits = 0;
            for (std::size_t i = 0; i < sizeof(T); ++i)
                bits = static_cast<std::make_unsigned_t<T>>((bits << 8) | _data[_pos + i]);
            _pos += sizeof(T);
            value = static_cast<T>(bits);
            return true;
        }

        // Unknown enum values are kept: the receiver decides what to do with them.
        template <class T>
            requires std::is_enum_v<T>
        bool read(T &value)
        {
            std::underlying_type_t<T> raw{};
            if (!read(raw))
                return false;
            value = static_cast<T>(raw);
            return true;
        }

        bool read(std::string &value) { return string(value); }

        template <class T>
        bool read(std::vector<T> &values) { return vector(values, 65535); }

        template <class T, std::size_t N>
        bool read(std::array<T, N> &values)
        {
            for (auto &value : values)
                if (!read(value))
                    return false;
            return true;
        }

        template <class T>
            requires MemberSerializable<T, ByteReader>
        bool read(T &value) { return _ok && value.serialize(*this) && _ok; }
    };

    // Encodes a serializable value into a new buffer.
    template <class T>
    std::vector<std::uint8_t> toBytes(T const &value)
    {
        std::vector<std::uint8_t> out;
        ByteWriter writer(out);
        writer(value);
        return out;
    }

    // Decodes a whole buffer: fails on any error or on trailing bytes.
    template <class T>
    bool fromBytes(std::span<const std::uint8_t> data, T &value)
    {
        ByteReader reader(data);
        return reader(value) && reader.finished();
    }
}

#endif /* !BYTEREADER_HPP_ */
