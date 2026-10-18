/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SeqMath
*/

#ifndef SEQMATH_HPP_
#define SEQMATH_HPP_

#include <cstdint>

namespace rengine::net
{
    // True if 16-bit sequence number `a` is newer than `b`, handling wrap-around.
    inline bool seqNewer(std::uint16_t a, std::uint16_t b)
    {
        return a != b && static_cast<std::uint16_t>(a - b) < 32768;
    }

    // How far `a` is ahead of `b` (0 when equal or behind).
    inline std::uint16_t seqDistance(std::uint16_t a, std::uint16_t b)
    {
        return seqNewer(a, b) ? static_cast<std::uint16_t>(a - b) : 0;
    }
}

#endif /* !SEQMATH_HPP_ */
