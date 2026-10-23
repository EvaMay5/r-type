/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerSystems
*/

#ifndef SERVERSYSTEMS_HPP_
#define SERVERSYSTEMS_HPP_

#include <memory>
#include "Engine.hpp"
#include "GameServer.hpp"
#include "Lobby.hpp"
#include "NetworkReceiveSystem.hpp"
#include "PlayerControlSystem.hpp"
#include "EnemySpawnSystem.hpp"
#include "SnapshotSystem.hpp"
#include "LobbySystem.hpp"

namespace rtype
{
    inline void registerServerSystems(rengine::Engine &engine, GameServer &server, Lobby &lobby)
    {
        using rengine::SystemStage;
        engine.registerSystem(std::make_unique<NetworkReceiveSystem>(server, lobby), SystemStage::PreUpdate);
        engine.registerSystem(std::make_unique<PlayerControlSystem>(server), SystemStage::PreUpdate);
        engine.registerSystem(std::make_unique<EnemySpawnSystem>(server), SystemStage::PostUpdate);
        engine.registerSystem(std::make_unique<SnapshotSystem>(server), SystemStage::PostUpdate);
        engine.registerSystem(std::make_unique<LobbySystem>(lobby), SystemStage::PostUpdate);
    }
}

#endif /* !SERVERSYSTEMS_HPP_ */
