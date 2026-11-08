/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Movement prédiction pour pas avoir de lag sur le server
*/

#ifndef MOVEMENT_HPP_
#define MOVEMENT_HPP_

#include <algorithm>
#include <cstdint>
#include "Vector2.hpp"
#include "Protocol.hpp"

namespace rtype {
    constexpr float SHIP_SPEED = 3.f;
    constexpr float SHIP_HITBOX_W = 34.f;
    constexpr float SHIP_HITBOX_H = 18.f;

    inline rengine::Vector2f applyMove(rengine::Vector2f pos, std::uint8_t keys,
                                       rengine::Vector2f area, float speed = SHIP_SPEED)
    {
        if (keys & net::Left)
            pos.x -= speed;
        if (keys & net::Right)
            pos.x += speed;
        if (keys & net::Up)
            pos.y -= speed;
        if (keys & net::Down)
            pos.y += speed;
        pos.x = std::clamp(pos.x, 0.f, area.x - SHIP_HITBOX_W);
        pos.y = std::clamp(pos.y, 0.f, area.y - SHIP_HITBOX_H);
        return pos;
    }
}

#endif /* !MOVEMENT_HPP_ */
