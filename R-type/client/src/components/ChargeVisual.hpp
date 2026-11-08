/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ChargeVisual
*/

#ifndef CHARGEVISUAL_HPP_
#define CHARGEVISUAL_HPP_

#include <cstdint>

namespace rtype {
    // Replicated charge level (see Charge.hpp): the current charge of a player ship, or the
    // level a charged beam was fired with. 0 means not charging.
    struct ChargeLevel
    {
        std::uint8_t level = 0;
    };

    // Tags the particle effect drawn in front of a charging ship.
    struct ChargeGlow
    {};
}

#endif /* !CHARGEVISUAL_HPP_ */
