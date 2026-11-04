/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Vector2
*/

#ifndef VECTOR2_HPP_
#define VECTOR2_HPP_

namespace rengine {
    // Engine-side 2D vector, so the core does not depend on a graphics library.
    struct Vector2f
    {
        float x = 0.f;
        float y = 0.f;

        constexpr Vector2f operator+(Vector2f const &o) const { return {x + o.x, y + o.y}; }
        constexpr Vector2f operator-(Vector2f const &o) const { return {x - o.x, y - o.y}; }
        constexpr Vector2f operator*(float k) const { return {x * k, y * k}; }
        constexpr Vector2f &operator+=(Vector2f const &o)
        {
            x += o.x;
            y += o.y;
            return *this;
        }
        constexpr bool operator==(Vector2f const &) const = default;
    };
}

#endif /* !VECTOR2_HPP_ */
