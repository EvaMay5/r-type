/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Velocity
*/

#ifndef VELOCITY_HPP_
#define VELOCITY_HPP_

namespace rengine {
    struct Velocity
    {
        float x = 0;
        float y = 0;

        Velocity() {}
        Velocity(float x, float y) :
            x(x),
            y(y)
        {}
    };

}

#endif /* !VELOCITY_HPP_ */
