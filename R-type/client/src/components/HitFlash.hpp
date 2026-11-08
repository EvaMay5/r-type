/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** HitFlash
*/

#ifndef HITFLASH_HPP_
#define HITFLASH_HPP_

#include <cstdint>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>

namespace rtype {
    // Blinks the sprite for a moment when the replicated health drops.
    struct HitFlash
    {
        std::uint8_t lastHealth = 0;
        bool flashing = false;
        sf::Clock since;

        void onHealth(std::uint8_t health)
        {
            if (lastHealth != 0 && health < lastHealth) {
                flashing = true;
                since.restart();
            }
            lastHealth = health;
        }
    };
}

#endif /* !HITFLASH_HPP_ */
