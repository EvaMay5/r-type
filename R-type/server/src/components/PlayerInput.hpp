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
#include "Messages.hpp"
#include "Movement.hpp"

namespace rtype {
    struct PlayerInput {
        static constexpr std::size_t MAX_QUEUED = rtnp::INPUT_HISTORY;

        std::uint8_t keys = 0;
        float speed = SHIP_SPEED;
        int fireCooldown = 0;
        std::deque<rtnp::InputFrame> queue;
        std::uint32_t lastApplied = 0;
    };
}

#endif /* !PLAYERINPUT_HPP_ */
