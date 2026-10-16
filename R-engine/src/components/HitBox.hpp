/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** HitBox
*/

#ifndef HITBOX_HPP_
    #define HITBOX_HPP_

    #include <SFML/Graphics.hpp>
    #include <memory>

namespace rengine {
    struct HitBox {
        std::unique_ptr<sf::Shape> shape;

        HitBox(float radius) : shape(std::make_unique<sf::CircleShape>(radius)) {};
        HitBox(float width, float height) : shape(std::make_unique<sf::RectangleShape>()) {};
    };
}

#endif /* !HITBOX_HPP_ */
