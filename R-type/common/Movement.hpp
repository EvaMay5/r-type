/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Movement
*/

#ifndef MOVEMENT_HPP_
#define MOVEMENT_HPP_

#include <algorithm>
#include <cstdint>
#include "Protocol.hpp"
#include "Vector2.hpp"
#include "GameConstants.hpp"

namespace rtype
{
    inline constexpr float SHIP_SPEED = 8.f;

    inline rengine::Vector2f shipDirection(std::uint8_t buttons)
    {
        return {
            ((buttons & rtnp::Buttons::RIGHT) ? 1.f : 0.f) - ((buttons & rtnp::Buttons::LEFT) ? 1.f : 0.f),
            ((buttons & rtnp::Buttons::DOWN) ? 1.f : 0.f) - ((buttons & rtnp::Buttons::UP) ? 1.f : 0.f),
        };
    }

    inline rengine::Vector2f applyMove(rengine::Vector2f position, std::uint8_t buttons)
    {
        position += shipDirection(buttons) * SHIP_SPEED;
        position.x = std::clamp(position.x, 0.f, rtnp::PLAYFIELD_WIDTH - SHIP_W);
        position.y = std::clamp(position.y, 0.f, rtnp::PLAYFIELD_HEIGHT - SHIP_H);
        return position;
    }
}

#endif /* !MOVEMENT_HPP_ */
