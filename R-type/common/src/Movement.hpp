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
#include <SFML/System/Vector2.hpp>
#include "Protocol.hpp"

namespace rtype
{
    constexpr float SHIP_SPEED = 2.f;
    constexpr float SHIP_HITBOX_W = 34.f;
    constexpr float SHIP_HITBOX_H = 18.f;

    // One tick of ship movement. The client predicts with it, so it must give
    // the same result as the server's PlayerControlSystem + PositionSystem.
    inline sf::Vector2f applyMove(sf::Vector2f pos, std::uint8_t keys, sf::Vector2f area)
    {
        if (keys & net::Left) pos.x -= SHIP_SPEED;
        if (keys & net::Right) pos.x += SHIP_SPEED;
        if (keys & net::Up) pos.y -= SHIP_SPEED;
        if (keys & net::Down) pos.y += SHIP_SPEED;
        pos.x = std::clamp(pos.x, 0.f, area.x - SHIP_HITBOX_W);
        pos.y = std::clamp(pos.y, 0.f, area.y - SHIP_HITBOX_H);
        return pos;
    }
}

#endif /* !MOVEMENT_HPP_ */
