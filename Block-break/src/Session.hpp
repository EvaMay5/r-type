/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** Session
*/

#ifndef BLOCKBREAK_SESSION_HPP_
#define BLOCKBREAK_SESSION_HPP_

#include "Config.hpp"

namespace blockbreak {
    // What survives scene changes: one run, from the title screen to game over.
    struct Session
    {
        int score = 0;
        int lives = START_LIVES;

        void reset()
        {
            score = 0;
            lives = START_LIVES;
        }
    };
}

#endif /* !BLOCKBREAK_SESSION_HPP_ */
