/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** Hud
*/

#ifndef BLOCKBREAK_HUD_HPP_
#define BLOCKBREAK_HUD_HPP_

#include <string>

namespace blockbreak {
    // Rewrites the entity's Text each tick: {score} and {lives} are replaced by their values.
    struct Hud
    {
        std::string format;
    };
}

#endif /* !BLOCKBREAK_HUD_HPP_ */
