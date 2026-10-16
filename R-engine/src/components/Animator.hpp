/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Animator.hpp
*/

#ifndef ANIMATOR_HPP_
#define ANIMATOR_HPP_

#include <SFML/Graphics.hpp>

namespace rengine {
    struct Animator {
        int idx = 0;
        int frameRate = 100;
        sf::Clock clock;

        Animator() {};
        Animator(int frameRate) : frameRate(frameRate) {};
    };
}

#endif /* !ANIMATOR_HPP_ */
