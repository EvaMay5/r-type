/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Transform.hpp
*/

#ifndef TRANSFORM_HPP_
#define TRANSFORM_HPP_

#include <SFML/System/Vector2.hpp>

namespace rengine {
    struct Transform {
        sf::Vector2f position{0.f, 0.f};
        sf::Angle rotation = sf::radians(0.f);
        sf::Vector2f scale{1.f, 1.f};

        Transform() {};
        Transform(float posX, float posY) : position({posX, posY}) {};
        Transform(float posX, float posY, float rotation) : position({posX, posY}), rotation(sf::degrees(rotation)) {};
        Transform(float posX, float posY, float rotation, float scale) : position({posX, posY}), rotation(sf::degrees(rotation)), scale({scale, scale}) {};
        Transform(float posX, float posY, float rotation, float scaleX, float scaleY) : position({posX, posY}), rotation(sf::degrees(rotation)), scale({scaleX, scaleY}) {};
    };
}

#endif /* !TRANSFORM_HPP_ */
