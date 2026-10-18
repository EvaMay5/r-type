/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** HitBox
*/

#ifndef HITBOX_HPP_
    #define HITBOX_HPP_

    #include <SFML/Graphics/Rect.hpp>
    #include <SFML/System/Vector2.hpp>

namespace rengine {
    // Axis-aligned box, relative to the entity's Transform position.
    struct HitBox {
        sf::Vector2f size;
        sf::Vector2f offset{0.f, 0.f};

        HitBox(float width, float height) : size({width, height}) {};
        HitBox(float width, float height, float offsetX, float offsetY) : size({width, height}), offset({offsetX, offsetY}) {};

        sf::FloatRect bounds(sf::Vector2f position) const
        {
            return sf::FloatRect(position + offset, size);
        }
    };
}

#endif /* !HITBOX_HPP_ */
