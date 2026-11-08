/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** BlockBreakBindings
*/

#ifndef BLOCKBREAK_BLOCKBREAKBINDINGS_HPP_
#define BLOCKBREAK_BLOCKBREAKBINDINGS_HPP_

#include "SceneManager.hpp"
#include "Session.hpp"

namespace blockbreak {
    // The game's components and behaviors, readable from the scene and prefab JSON files.
    void registerBlockBreakBindings(rengine::SceneManager &scenes, Session &session);
}

#endif /* !BLOCKBREAK_BLOCKBREAKBINDINGS_HPP_ */
