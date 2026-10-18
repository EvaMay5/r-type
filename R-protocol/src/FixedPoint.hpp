/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** FixedPoint
*/

#ifndef FIXEDPOINT_HPP_
#define FIXEDPOINT_HPP_

#include <algorithm>
#include <cmath>
#include <cstdint>

// Wire types `pos` and `vel` (section 2). No floating point goes on the wire.
namespace rtnp
{
    inline constexpr float POS_SCALE = 4.f;  // 1/4 pixel
    inline constexpr float VEL_SCALE = 16.f; // 1/16 pixel per tick

    inline std::int16_t toFixed(float value, float scale)
    {
        float const scaled = std::round(value * scale);
        return static_cast<std::int16_t>(std::clamp(scaled, -32768.f, 32767.f));
    }

    inline std::int16_t toPos(float px) { return toFixed(px, POS_SCALE); }
    inline float fromPos(std::int16_t v) { return v / POS_SCALE; }
    inline std::int16_t toVel(float pxPerTick) { return toFixed(pxPerTick, VEL_SCALE); }
    inline float fromVel(std::int16_t v) { return v / VEL_SCALE; }
}

#endif /* !FIXEDPOINT_HPP_ */
