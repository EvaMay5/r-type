/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerSceneBindings
*/

#ifndef SERVERSCENEBINDINGS_HPP_
#define SERVERSCENEBINDINGS_HPP_

#include <cstdint>
#include "SceneManager.hpp"

namespace rtype {
    class Lobby;
    class World;

    void registerServerSceneBindings(rengine::SceneManager &scenes, World &world, Lobby &lobby,
                                     std::uint16_t roomId);
}

#endif /* !SERVERSCENEBINDINGS_HPP_ */
