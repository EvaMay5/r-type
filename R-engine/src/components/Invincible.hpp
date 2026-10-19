/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** Invincible
*/

#ifndef INVINSIBLE_HPP_
    #define INVINSIBLE_HPP_

    #include <SFML/System/Clock.hpp>

namespace rengine {
    struct Invincible {
        static constexpr ALWAYS = -1;
        int time;
        sf::Clock clock;
        Invincible() : time(ALWAYS) {};
        Invincible(int timeMilliseconds) : time(timeMilliseconds) {
            clock.start();
        };
    };
}

#endif /* !INVINSIBLE_HPP_ */
