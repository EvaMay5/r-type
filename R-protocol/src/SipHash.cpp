/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SipHash
*/

#include <bit>
#include "SipHash.hpp"

namespace
{
    std::uint64_t readLittleEndian64(const std::uint8_t *p)
    {
        std::uint64_t v = 0;

        for (int i = 7; i >= 0; --i)
            v = (v << 8) | p[i];
        return v;
    }

    struct SipState {
        std::uint64_t v0, v1, v2, v3;

        void round()
        {
            v0 += v1; v1 = std::rotl(v1, 13); v1 ^= v0; v0 = std::rotl(v0, 32);
            v2 += v3; v3 = std::rotl(v3, 16); v3 ^= v2;
            v0 += v3; v3 = std::rotl(v3, 21); v3 ^= v0;
            v2 += v1; v1 = std::rotl(v1, 17); v1 ^= v2; v2 = std::rotl(v2, 32);
        }

        void compress(std::uint64_t m)
        {
            v3 ^= m;
            round();
            round();
            v0 ^= m;
        }
    };
}

std::uint64_t rtnp::sipHash24(SipKey const &key, std::span<const std::uint8_t> data)
{
    std::uint64_t const k0 = readLittleEndian64(key.data());
    std::uint64_t const k1 = readLittleEndian64(key.data() + 8);
    SipState s{
        k0 ^ 0x736f6d6570736575ULL,
        k1 ^ 0x646f72616e646f6dULL,
        k0 ^ 0x6c7967656e657261ULL,
        k1 ^ 0x7465646279746573ULL,
    };
    std::size_t const blocks = data.size() / 8;

    for (std::size_t i = 0; i < blocks; ++i)
        s.compress(readLittleEndian64(data.data() + i * 8));

    std::uint64_t last = std::uint64_t(data.size() & 0xFF) << 56;
    for (std::size_t i = 0; i < data.size() % 8; ++i)
        last |= std::uint64_t(data[blocks * 8 + i]) << (8 * i);
    s.compress(last);

    s.v2 ^= 0xFF;
    for (int i = 0; i < 4; ++i)
        s.round();
    return s.v0 ^ s.v1 ^ s.v2 ^ s.v3;
}
