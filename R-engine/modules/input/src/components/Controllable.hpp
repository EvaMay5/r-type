/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Controllable
*/

#ifndef CONTROLLABLE_HPP_
#define CONTROLLABLE_HPP_

namespace rengine {
    struct Controllable
    {
        float speed = 1.f;

        Controllable() {}
        Controllable(float speed) :
            speed(speed)
        {}
    };
}

#endif /* !CONTROLLABLE_HPP_ */
