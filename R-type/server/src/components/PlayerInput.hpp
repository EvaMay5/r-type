/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PlayerInput
*/

#ifndef PLAYERINPUT_HPP_
#define PLAYERINPUT_HPP_

#include <cstdint>

namespace rtype {
    // Last input received from the client that owns this ship.
    struct PlayerInput {
        std::uint8_t keys = 0;     // rtype::net::InputFlags
        bool shootPressed = false; // set on a Shoot press, cleared once the missile is fired
        float speed = 2.f;
    };
}

#endif /* !PLAYERINPUT_HPP_ */
