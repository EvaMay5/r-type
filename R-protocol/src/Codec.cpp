/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Codec
*/

#include "Codec.hpp"

bool rtnp::Reader::u8(std::uint8_t &out)
{
    if (!need(1))
        return false;
    out = _data[_pos++];
    return true;
}

bool rtnp::Reader::u16(std::uint16_t &out)
{
    if (!need(2))
        return false;
    out = static_cast<std::uint16_t>((_data[_pos] << 8) | _data[_pos + 1]);
    _pos += 2;
    return true;
}

bool rtnp::Reader::u32(std::uint32_t &out)
{
    if (!need(4))
        return false;
    out = (std::uint32_t(_data[_pos]) << 24) | (std::uint32_t(_data[_pos + 1]) << 16)
        | (std::uint32_t(_data[_pos + 2]) << 8) | std::uint32_t(_data[_pos + 3]);
    _pos += 4;
    return true;
}

bool rtnp::Reader::u64(std::uint64_t &out)
{
    std::uint32_t high = 0;
    std::uint32_t low = 0;

    if (!need(8))
        return false;
    u32(high);
    u32(low);
    out = (std::uint64_t(high) << 32) | low;
    return true;
}

bool rtnp::Reader::i16(std::int16_t &out)
{
    std::uint16_t raw = 0;

    if (!u16(raw))
        return false;
    out = static_cast<std::int16_t>(raw);
    return true;
}

bool rtnp::Reader::boolean(bool &out)
{
    if (!need(1) || _data[_pos] > 1)
        return false;
    out = _data[_pos++] == 1;
    return true;
}

bool rtnp::Reader::str(std::string &out, std::size_t maxLen)
{
    if (!need(1))
        return false;
    std::size_t const len = _data[_pos];
    if (len == 0 || len > maxLen || !need(1 + len))
        return false;
    for (std::size_t i = 0; i < len; ++i) {
        std::uint8_t const c = _data[_pos + 1 + i];
        if (c < 0x20 || c > 0x7E)
            return false;
    }
    out.assign(reinterpret_cast<const char *>(_data + _pos + 1), len);
    _pos += 1 + len;
    return true;
}

bool rtnp::Reader::skip(std::size_t n)
{
    if (!need(n))
        return false;
    _pos += n;
    return true;
}

void rtnp::Writer::u8(std::uint8_t v)
{
    _out.push_back(v);
}

void rtnp::Writer::u16(std::uint16_t v)
{
    _out.push_back(static_cast<std::uint8_t>(v >> 8));
    _out.push_back(static_cast<std::uint8_t>(v));
}

void rtnp::Writer::u32(std::uint32_t v)
{
    u16(static_cast<std::uint16_t>(v >> 16));
    u16(static_cast<std::uint16_t>(v));
}

void rtnp::Writer::u64(std::uint64_t v)
{
    u32(static_cast<std::uint32_t>(v >> 32));
    u32(static_cast<std::uint32_t>(v));
}

void rtnp::Writer::i16(std::int16_t v)
{
    u16(static_cast<std::uint16_t>(v));
}

void rtnp::Writer::boolean(bool v)
{
    _out.push_back(v ? 1 : 0);
}

void rtnp::Writer::str(std::string_view s)
{
    std::size_t const len = s.size() > 255 ? 255 : s.size();

    u8(static_cast<std::uint8_t>(len));
    _out.insert(_out.end(), s.begin(), s.begin() + len);
}

void rtnp::Writer::zeros(std::size_t n)
{
    _out.insert(_out.end(), n, 0);
}

bool rtnp::isValidString(std::string_view s, std::size_t maxLen)
{
    if (s.empty() || s.size() > maxLen)
        return false;
    for (unsigned char c : s) {
        if (c < 0x20 || c > 0x7E)
            return false;
    }
    return true;
}
