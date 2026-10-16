/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** HitBox
*/

#ifndef HITBOX_HPP_
    #define HITBOX_HPP_

    #include <SFML/Graphics.hpp>
    #include <variant>

namespace rengine {
    struct HitBox {
        std::variant<sf::CircleShape, sf::RectangleShape> shape;

        HitBox(float radius) : shape(sf::CircleShape(radius)) {};
        HitBox(float width, float height) : shape(sf::RectangleShape({width, height})) {};

        void setPosition(sf::Vector2f pos)
        {
            std::visit([&](auto &s) { s.setPosition(pos); }, shape);
        }

        sf::FloatRect getGlobalBounds() const
        {
            return std::visit([](const auto &s) { return s.getGlobalBounds(); }, shape);
        }
    };
}

#endif /* !HITBOX_HPP_ */
