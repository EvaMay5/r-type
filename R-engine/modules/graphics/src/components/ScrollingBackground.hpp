/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ScrollingBackground
*/

#ifndef SCROLLINGBACKGROUND_HPP_
#define SCROLLINGBACKGROUND_HPP_

#include <SFML/System/Clock.hpp>

namespace rengine {
    struct ScrollingBackground
    {
        int frameDuration;
        sf::Clock clock;

        ScrollingBackground(int frameDuration) :
            frameDuration(frameDuration)
        {}
    };
}

#endif /* !SCROLLINGBACKGROUND_HPP_ */
