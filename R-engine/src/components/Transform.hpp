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
    };
}

#endif /* !TRANSFORM_HPP_ */
