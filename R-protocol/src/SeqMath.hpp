/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SeqMath
*/

#ifndef SEQMATH_HPP_
#define SEQMATH_HPP_

#include <cstdint>

namespace rtnp
{
    // True if `a` is newer than `b`, handling 16-bit wrap-around (section 4).
    // Never compare sequence numbers with a plain `<`.
    constexpr bool seqNewer(std::uint16_t a, std::uint16_t b)
    {
        return (a > b && a - b <= 32768) || (a < b && b - a > 32768);
    }

    // Number of steps from `from` forward to `to` (mod 2^16).
    constexpr std::uint16_t seqDistance(std::uint16_t from, std::uint16_t to)
    {
        return static_cast<std::uint16_t>(to - from);
    }
}

#endif /* !SEQMATH_HPP_ */
