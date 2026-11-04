/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkIdentity
*/

#ifndef NETWORKIDENTITY_HPP_
#define NETWORKIDENTITY_HPP_

#include <cstdint>

namespace rengine {
    struct NetworkIdentity
    {
        std::uint32_t netId = 0;
        std::uint8_t type = 0;

        NetworkIdentity() {}
        NetworkIdentity(std::uint32_t netId, std::uint8_t type) :
            netId(netId),
            type(type)
        {}
    };
}

#endif /* !NETWORKIDENTITY_HPP_ */
