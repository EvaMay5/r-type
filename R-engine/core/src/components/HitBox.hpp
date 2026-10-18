/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** HitBox
*/

#ifndef HITBOX_HPP_
    #define HITBOX_HPP_

    #include "Rect.hpp"

namespace rengine {
    // Collision box relative to the entity's Transform position.
    // A circle is approximated by its bounding square, like before.
    struct HitBox {
        Vector2f size;
        Vector2f offset{0.f, 0.f};

        HitBox(float radius) : size({radius * 2.f, radius * 2.f}) {};
        HitBox(float width, float height) : size({width, height}) {};
        HitBox(float width, float height, float offsetX, float offsetY) : size({width, height}), offset({offsetX, offsetY}) {};

        FloatRect boundsAt(Vector2f position) const
        {
            return FloatRect{position + offset, size};
        }
    };
}

#endif /* !HITBOX_HPP_ */
