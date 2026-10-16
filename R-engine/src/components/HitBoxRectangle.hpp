/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** HitBoxRectangle
*/

#ifndef HITBOXRECTANGLE_HPP_
#define HITBOXRECTANGLE_HPP_


namespace rengine {
    struct HitBoxRectangle {
        int width;
        int height;

        HitBoxRectangle(int width, int height) : width(width), height(height) {}; 
    };
}

#endif /* !HITBOXRECTANGLE_HPP_ */
