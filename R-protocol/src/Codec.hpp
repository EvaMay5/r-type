/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Codec
*/

#ifndef CODEC_HPP_
#define CODEC_HPP_

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rtnp
{
    // Bounds-checked big-endian reader (section 9.4). Every read returns false
    // instead of reading past the end; the position only moves on success.
    class Reader
    {
    public:
        Reader(std::span<const std::uint8_t> data) : _data(data.data()), _size(data.size()) {}
        Reader(const std::uint8_t *data, std::size_t size) : _data(data), _size(size) {}

        bool u8(std::uint8_t &out);
        bool u16(std::uint16_t &out);
        bool u32(std::uint32_t &out);
        bool u64(std::uint64_t &out);
        bool i16(std::int16_t &out);
        // Strictly 0 or 1, anything else is malformed.
        bool boolean(bool &out);
        // u8 length (1..maxLen) + printable ASCII bytes (0x20-0x7E).
        bool str(std::string &out, std::size_t maxLen);
        bool skip(std::size_t n);

        std::size_t remaining() const { return _size - _pos; }
        bool done() const { return _pos == _size; }

    private:
        bool need(std::size_t n) const { return n <= _size - _pos; }

        const std::uint8_t *_data;
        std::size_t _size;
        std::size_t _pos = 0;
    };

    // Big-endian writer appending to a byte vector.
    class Writer
    {
    public:
        explicit Writer(std::vector<std::uint8_t> &out) : _out(out) {}

        void u8(std::uint8_t v);
        void u16(std::uint16_t v);
        void u32(std::uint32_t v);
        void u64(std::uint64_t v);
        void i16(std::int16_t v);
        void boolean(bool v);
        // Writes at most 255 bytes; callers validate strings before sending.
        void str(std::string_view s);
        void zeros(std::size_t n);

        std::size_t size() const { return _out.size(); }

    private:
        std::vector<std::uint8_t> &_out;
    };

    // String rules of section 2: 1..maxLen bytes of printable ASCII.
    bool isValidString(std::string_view s, std::size_t maxLen);
}

#endif /* !CODEC_HPP_ */
