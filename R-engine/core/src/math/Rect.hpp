/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Rect
*/

#ifndef RECT_HPP_
#define RECT_HPP_

#include "Vector2.hpp"

namespace rengine {
    // Axis-aligned rectangle: position is the top-left corner.
    struct FloatRect
    {
        Vector2f position;
        Vector2f size;

        constexpr float left() const { return position.x; }
        constexpr float top() const { return position.y; }
        constexpr float right() const { return position.x + size.x; }
        constexpr float bottom() const { return position.y + size.y; }

        constexpr bool intersects(FloatRect const &o) const
        {
            return left() < o.right() && o.left() < right() && top() < o.bottom() &&
                   o.top() < bottom();
        }
    };
}

#endif /* !RECT_HPP_ */
