/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PlayerShip.hpp
*/

#ifndef PLAYERSHIP_HPP_
#define PLAYERSHIP_HPP_

namespace rtype {
    // Ships are moved by the network, not by a Velocity: their vertical speed
    // is kept here, for the tilt animation.
    struct PlayerShip {
        float verticalSpeed = 0.f;
    };
}

#endif /* !PLAYERSHIP_HPP_ */
