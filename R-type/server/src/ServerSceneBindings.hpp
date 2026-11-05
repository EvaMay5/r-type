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

    // R-Type server scene vocabulary:
    //   components "NetworkIdentity": { "type": "Enemy" } (a fresh netId is assigned),
    //              "Script": "enemy", "PlayerInput": {}
    //   behaviors  "waves", "loseWhenNoPlayers", "returnToLobby"
    void registerServerSceneBindings(rengine::SceneManager &scenes, GameServer &server,
                                     Lobby &lobby);
}

#endif /* !SERVERSCENEBINDINGS_HPP_ */
