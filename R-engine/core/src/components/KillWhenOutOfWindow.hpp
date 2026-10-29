/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** KillWhenOutOfWindow
*/

#ifndef KILLWHENOUTOFWINDOW_HPP_
    #define KILLWHENOUTOFWINDOW_HPP_

namespace rengine {
    // Publishes a DeathEvent once the hitbox is fully outside the world,
    // grown by `margin` pixels on each side (so entities can spawn off-screen).
    struct KillWhenOutOfWindow {
        float margin = 0.f;
    };
}

#endif /* !KILLWHENOUTOFWINDOW_HPP_ */
