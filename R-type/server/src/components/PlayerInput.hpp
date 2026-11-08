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
    struct PlayerInput
    {
        static constexpr std::size_t MAX_QUEUED = 4;

        std::uint8_t keys = 0;
        bool shootPressed = false;
        unsigned int chargeTicks = 0;
        float speed = SHIP_SPEED;
        std::deque<std::pair<std::uint32_t, std::uint8_t>> queue;
        std::uint32_t lastApplied = 0;
    };
}

#endif /* !PLAYERINPUT_HPP_ */
