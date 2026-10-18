/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Replicated
*/

#ifndef REPLICATED_HPP_
#define REPLICATED_HPP_

#include <cstdint>
#include "Protocol.hpp"

namespace rtype {
    // Entity sent to clients in WORLD_SNAPSHOT. `netId` is the protocol
    // entity_id: never reused within a game, unlike registry indices.
    struct Replicated {
        std::uint32_t netId;
        rtnp::EntityType type;
        std::uint8_t variant = 0;
    };
}

#endif /* !REPLICATED_HPP_ */
