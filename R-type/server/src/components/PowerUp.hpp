/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PowerUp
*/

#ifndef POWERUP_HPP_
#define POWERUP_HPP_

#include "Protocol.hpp"

namespace rtype {
    struct PowerUp
    {
        net::PowerUpKind kind = net::PowerUpKind::ExtraShot;
    };
}

#endif /* !POWERUP_HPP_ */
