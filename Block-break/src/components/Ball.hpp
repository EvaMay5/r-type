/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** Ball
*/

#ifndef BLOCKBREAK_BALL_HPP_
#define BLOCKBREAK_BALL_HPP_

namespace blockbreak {
    struct Ball
    {
        float baseSpeed = 7.f;
        float speed = 7.f;
        float speedUp = 0.08f;
        float maxSpeed = 13.f;
        // Held on the paddle until the player launches it.
        bool stuck = true;
    };
}

#endif /* !BLOCKBREAK_BALL_HPP_ */
