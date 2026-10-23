/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipMovement
*/

#ifndef SHIPMOVEMENT_HPP_
#define SHIPMOVEMENT_HPP_

#include <algorithm>
#include <cstdint>
#include "Protocol.hpp"
#include "Vector2.hpp"
#include "GameConstants.hpp"

// Ship movement shared by the server (authority) and the client (prediction),
// so a predicted ship ends up where the server puts it.
namespace rtype
{
    inline constexpr float SHIP_SPEED = 8.f; // pixels per tick

    // -1, 0 or 1 on each axis, from rtnp::Buttons bits.
    inline rengine::Vector2f shipDirection(std::uint8_t buttons)
    {
        return {
            ((buttons & rtnp::Buttons::RIGHT) ? 1.f : 0.f) - ((buttons & rtnp::Buttons::LEFT) ? 1.f : 0.f),
            ((buttons & rtnp::Buttons::DOWN) ? 1.f : 0.f) - ((buttons & rtnp::Buttons::UP) ? 1.f : 0.f),
        };
    }

    // One tick of movement, as ShipControlSystem + PositionSystem (KeepInWindow) do it.
    inline rengine::Vector2f moveShip(rengine::Vector2f position, std::uint8_t buttons)
    {
        position += shipDirection(buttons) * SHIP_SPEED;
        position.x = std::clamp(position.x, 0.f, rtnp::PLAYFIELD_WIDTH - SHIP_W);
        position.y = std::clamp(position.y, 0.f, rtnp::PLAYFIELD_HEIGHT - SHIP_H);
        return position;
    }
}

#endif /* !SHIPMOVEMENT_HPP_ */
