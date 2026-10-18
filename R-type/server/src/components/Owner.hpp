/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Owner
*/

#ifndef OWNER_HPP_
#define OWNER_HPP_

#include <cstdint>

namespace rtype {
    // Player slot that fired this entity (used to credit kills).
    struct Owner {
        std::uint8_t slot;
    };
}

#endif /* !OWNER_HPP_ */
