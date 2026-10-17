/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ScrollingBackground
*/

#ifndef SCROLLINGBACKGROUND_HPP_
    #define SCROLLINGBACKGROUND_HPP_

namespace rengine {
    struct ScrollingBackground {
        float speed;
        float offset = 0.f;

        ScrollingBackground(float speed) : speed(speed) {};
    };
}

#endif /* !SCROLLINGBACKGROUND_HPP_ */
