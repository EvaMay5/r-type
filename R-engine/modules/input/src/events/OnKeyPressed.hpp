/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** OnKeyPressed.hpp
*/

#ifndef ONKEYPRESSED_HPP_
#define ONKEYPRESSED_HPP_

#include <SFML/Graphics.hpp>

namespace rengine {
    struct OnKeyPressed
    {
        const sf::Event::KeyPressed &event;
    };
}

#endif /* ONKEYPRESSED_HPP_ */
