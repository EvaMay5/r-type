/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** KillWhenOutOfWindow
*/

#ifndef KILLWHENOUTOFWINDOW_HPP_
    #define KILLWHENOUTOFWINDOW_HPP_

namespace rengine {
    // Destroyed once its HitBox is fully outside the world (EngineConfig::worldSize)
    // by more than `margin` pixels, so entities can spawn just off-screen.
    struct KillWhenOutOfWindow {
        float margin = 64.f;
    };
}

#endif /* !KILLWHENOUTOFWINDOW_HPP_ */
