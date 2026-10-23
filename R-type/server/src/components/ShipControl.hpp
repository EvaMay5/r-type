/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipControl
*/

#ifndef SHIPCONTROL_HPP_
#define SHIPCONTROL_HPP_

#include <cstdint>
#include "ShipMovement.hpp"

namespace rtype {
    // Buttons applied this tick (rtnp::Buttons bits), set from PLAYER_INPUT.
    struct ShipControl {
        std::uint8_t buttons = 0;
        float speed = SHIP_SPEED; // pixels per tick
        int fireCooldown = 0;  // ticks before the next shot
    };
}

#endif /* !SHIPCONTROL_HPP_ */
