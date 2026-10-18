/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Replicated.hpp
*/

#ifndef REPLICATED_HPP_
#define REPLICATED_HPP_

#include <cstdint>
#include "Protocol.hpp"

namespace rtype {
    // Entities with this component are sent to the clients in every snapshot.
    // netId is not the entity index: the registry reuses indices, netIds never.
    struct Replicated {
        std::uint32_t netId;
        protocol::EntityKind kind;
        std::uint8_t owner = 0;
    };
}

#endif /* !REPLICATED_HPP_ */
