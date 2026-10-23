/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** FireRequest
*/

#ifndef FIREREQUEST_HPP_
#define FIREREQUEST_HPP_

#include <cstdint>
#include "Vector2.hpp"

namespace rtype {
    struct FireRequest {
        std::uint8_t slot;
        rengine::Vector2f muzzle;
    };
}

#endif /* !FIREREQUEST_HPP_ */
