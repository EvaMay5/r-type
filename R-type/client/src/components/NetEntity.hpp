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
    struct NetEntity {
        std::uint8_t flags = 0; // rtnp::EntityFlags
    };
}

#endif /* !NETENTITY_HPP_ */
