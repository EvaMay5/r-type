/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Weapon
*/

#ifndef WEAPON_HPP_
#define WEAPON_HPP_

namespace rtype {
    // Fires a missile while the Fire action is held, every `cooldown` ticks.
    struct Weapon {
        int cooldown = 12;
        int ticksLeft = 0;
    };
}

#endif /* !WEAPON_HPP_ */
