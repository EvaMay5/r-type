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

struct Sprite {
    std::string texture;
    sf::Vector2f scale{1.f, 1.f};
    int z = 0;
};

#endif /* !SPRITE_HPP_ */
