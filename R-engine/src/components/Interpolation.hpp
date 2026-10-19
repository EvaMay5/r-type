/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Interpolation
*/

#ifndef INTERPOLATION_HPP_
#define INTERPOLATION_HPP_

#include <SFML/System/Clock.hpp>
#include <SFML/System/Vector2.hpp>

namespace rengine {
    struct Interpolation {
        sf::Vector2f from{0.f, 0.f};
        sf::Vector2f to{0.f, 0.f};
        float duration = 1.f / 60.f;
        sf::Clock clock;

        Interpolation() {};
        Interpolation(sf::Vector2f position, float duration) : from(position), to(position), duration(duration) {};

        void retarget(sf::Vector2f current, sf::Vector2f target)
        {
            from = current;
            to = target;
            clock.restart();
        }
    };
}

#endif /* !INTERPOLATION_HPP_ */
