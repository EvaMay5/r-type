/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerSceneBindings
*/

#ifndef SERVERSCENEBINDINGS_HPP_
#define SERVERSCENEBINDINGS_HPP_

#include "SceneManager.hpp"

namespace rtype {
    class GameServer;
    class Lobby;

    void registerServerSceneBindings(rengine::SceneManager &scenes, GameServer &server,
                                     Lobby &lobby);
}

#endif /* !SERVERSCENEBINDINGS_HPP_ */
