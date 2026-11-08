/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Lifetime
*/

#ifndef LIFETIME_HPP_
#define LIFETIME_HPP_

namespace rtype {
    // Destroyed by the EffectSystem when it reaches 0 (visual effects such as explosions).
    struct Lifetime
    {
        int ticks = 0;
    };
}

#endif /* !LIFETIME_HPP_ */
