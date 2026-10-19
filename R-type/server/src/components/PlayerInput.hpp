/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PlayerInput
*/

#ifndef PLAYERINPUT_HPP_
#define PLAYERINPUT_HPP_

#include <cstdint>
#include <deque>
#include <utility>
#include "Movement.hpp"

namespace rtype {
    // Inputs of the client that owns this ship, applied one per tick like the client predicts them.
    struct PlayerInput {
        static constexpr std::size_t MAX_QUEUED = 4; // more would only add latency

        std::uint8_t keys = 0;     // rtype::net::InputFlags of the last applied input
        bool shootPressed = false; // set on a Shoot press, cleared once the missile is fired
        float speed = SHIP_SPEED;
        std::deque<std::pair<std::uint32_t, std::uint8_t>> queue; // (sequence, keys) not applied yet
        std::uint32_t lastApplied = 0; // sent back in snapshots so the client can reconcile
    };
}

#endif /* !PLAYERINPUT_HPP_ */
