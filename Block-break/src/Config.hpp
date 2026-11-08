/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** Config
*/

#ifndef BLOCKBREAK_CONFIG_HPP_
#define BLOCKBREAK_CONFIG_HPP_

namespace blockbreak {
    constexpr unsigned int TICK_RATE = 60;
    constexpr float WORLD_WIDTH = 1280.f;
    constexpr float WORLD_HEIGHT = 720.f;
    // The HUD band at the top of the screen: the ball bounces under it.
    constexpr float PLAYFIELD_TOP = 60.f;
    constexpr int START_LIVES = 3;
    // Widest bounce off the paddle, in degrees from the vertical.
    constexpr float MAX_BOUNCE_ANGLE = 60.f;
    constexpr char const *HIT_SOUND = "CMN.BD_00013.wav";
}

#endif /* !BLOCKBREAK_CONFIG_HPP_ */
