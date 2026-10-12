/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Sprite
*/

#ifndef SPRITE_HPP_
#define SPRITE_HPP_

#include <string>
#include <SFML/System/Vector2.hpp>

namespace rengine {
    struct Sprite {
        std::string texture;
        sf::IntRect textureRect;
        int zIndex = 0;
    };
}

#endif /* !SPRITE_HPP_ */
