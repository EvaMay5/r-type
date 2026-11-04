/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Transform.hpp
*/

#ifndef TRANSFORM_HPP_
#define TRANSFORM_HPP_

#include "Vector2.hpp"

namespace rengine {
    struct Transform
    {
        Vector2f position{0.f, 0.f};
        float rotation = 0.f; // degrees
        Vector2f scale{1.f, 1.f};

        Transform() {}
        Transform(float posX, float posY) :
            position({posX, posY})
        {}
        Transform(float posX, float posY, float rotation) :
            position({posX, posY}),
            rotation(rotation)
        {}
        Transform(float posX, float posY, float rotation, float scale) :
            position({posX, posY}),
            rotation(rotation),
            scale({scale, scale})
        {}
        Transform(float posX, float posY, float rotation, float scaleX, float scaleY) :
            position({posX, posY}),
            rotation(rotation),
            scale({scaleX, scaleY})
        {}
    };
}

#endif /* !TRANSFORM_HPP_ */
