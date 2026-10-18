/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Bounty
*/

#ifndef BOUNTY_HPP_
#define BOUNTY_HPP_

#include <cstdint>
#include <optional>

namespace rtype {
    // Score given to the last player who hit this entity when it is killed.
    struct Bounty {
        std::uint32_t points;
        std::optional<std::uint8_t> lastHitBy = std::nullopt;
    };
}

#endif /* !BOUNTY_HPP_ */
