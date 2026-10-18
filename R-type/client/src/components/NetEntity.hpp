/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetEntity
*/

#ifndef NETENTITY_HPP_
#define NETENTITY_HPP_

#include <cstdint>
#include "Protocol.hpp"

namespace rtype {
    // Local mirror of a server entity, updated from WORLD_SNAPSHOT.
    struct NetEntity {
        std::uint32_t netId;
        rtnp::EntityType type;
        std::uint8_t flags = 0;          // rtnp::EntityFlags
        std::uint64_t lastUpdateTick = 0; // engine tick of the last snapshot that had it
    };
}

#endif /* !NETENTITY_HPP_ */
