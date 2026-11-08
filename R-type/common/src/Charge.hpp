/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Charged shot rules shared by the server (gameplay) and the client (visuals)
*/

#ifndef CHARGE_HPP_
#define CHARGE_HPP_

#include <algorithm>
#include <array>
#include <cstdint>

namespace rtype::charge {
    // Holding Shoot for TICKS_PER_LEVEL ticks gains one level, up to MAX_LEVEL (3s at 60Hz).
    // Releasing with at least level 1 fires a charged beam; a quick tap only fires the
    // regular missile shot on press.
    constexpr unsigned int TICKS_PER_LEVEL = 36;
    constexpr std::uint8_t MAX_LEVEL = 5;
    constexpr unsigned int FULL_TICKS = TICKS_PER_LEVEL * MAX_LEVEL;
    constexpr float BEAM_SPEED = 9.f;

    struct BeamSpec
    {
        float width;
        float height;
        int damage;
    };

    // Indexed by level - 1. Sizes match the beam frames of charge.gif.
    constexpr std::array<BeamSpec, MAX_LEVEL> BEAMS = {{
        {16.f, 12.f, 2},
        {32.f, 12.f, 4},
        {48.f, 14.f, 6},
        {64.f, 14.f, 8},
        {80.f, 16.f, 10},
    }};

    constexpr std::uint8_t levelFor(unsigned int ticks)
    {
        return static_cast<std::uint8_t>(
            std::min<unsigned int>(ticks / TICKS_PER_LEVEL, MAX_LEVEL));
    }

    constexpr BeamSpec const &beam(std::uint8_t level)
    {
        return BEAMS[std::clamp<std::uint8_t>(level, 1, MAX_LEVEL) - 1];
    }
}

#endif /* !CHARGE_HPP_ */
