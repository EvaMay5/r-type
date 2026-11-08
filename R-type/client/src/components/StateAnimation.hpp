/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** StateAnimation
*/

#ifndef STATEANIMATION_HPP_
#define STATEANIMATION_HPP_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace rtype {
    // Plays clips[state] of the entity's Animation, state being the replicated
    // EntityState::state (clamped to the last clip).
    struct StateAnimation
    {
        std::shared_ptr<const std::vector<std::string>> clips;
        std::uint8_t state = 0;
    };
}

#endif /* !STATEANIMATION_HPP_ */
