/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerSceneBindings
*/

#include <stdexcept>
#include <string>
#include "ServerSceneBindings.hpp"
#include "HideWorldBehavior.hpp"
#include "Lobby.hpp"
#include "LoseWhenNoPlayersBehavior.hpp"
#include "NetState.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"
#include "ReturnToLobbyBehavior.hpp"
#include "Script.hpp"
#include "WavesBehavior.hpp"
#include "World.hpp"

using json = nlohmann::json;

namespace {
    rtype::net::EntityType entityType(json const &value)
    {
        if (value.is_number_unsigned())
            return static_cast<rtype::net::EntityType>(value.get<std::uint8_t>());
        std::string const name = value.get<std::string>();
        if (name == "Player")
            return rtype::net::EntityType::Player;
        if (name == "Enemy")
            return rtype::net::EntityType::Enemy;
        if (name == "PlayerMissile")
            return rtype::net::EntityType::PlayerMissile;
        if (name == "EnemyMissile")
            return rtype::net::EntityType::EnemyMissile;
        if (name == "Boss")
            return rtype::net::EntityType::Boss;
        if (name == "BossMissile")
            return rtype::net::EntityType::BossMissile;
        if (name == "BioBoss")
            return rtype::net::EntityType::BioBoss;
        if (name == "Zigzag")
            return rtype::net::EntityType::Zigzag;
        if (name == "Seeker")
            return rtype::net::EntityType::Seeker;
        if (name == "Walker")
            return rtype::net::EntityType::Walker;
        if (name == "Mine")
            return rtype::net::EntityType::Mine;
        if (name == "Hopper")
            return rtype::net::EntityType::Hopper;
        if (name == "Gunship")
            return rtype::net::EntityType::Gunship;
        if (name == "Warship")
            return rtype::net::EntityType::Warship;
        throw std::invalid_argument("unknown entity type \"" + name + "\"");
    }
}

void rtype::registerServerSceneBindings(rengine::SceneManager &scenes, World &world, Lobby &lobby,
                                        std::uint16_t roomId)
{
    scenes.registerComponent<rengine::NetworkIdentity>("NetworkIdentity", [&world](json const &p) {
        return rengine::NetworkIdentity(
            world.allocateNetId(),
            static_cast<std::uint8_t>(entityType(p.is_object() ? p.at("type") : p)));
    });
    scenes.registerComponent<rengine::Script>("Script", [](json const &p) {
        return rengine::Script(p.is_string() ? p.get<std::string>()
                                             : p.at("name").get<std::string>());
    });
    scenes.registerComponent<NetState>("NetState", [](json const &p) {
        return NetState{.value = p.is_object() ? p.value("value", std::uint8_t{0})
                                               : p.get<std::uint8_t>()};
    });
    scenes.registerComponent<PlayerInput>("PlayerInput", [](json const &p) {
        PlayerInput input{};
        if (p.is_object())
            input.speed = p.value("speed", input.speed);
        return input;
    });

    scenes.registerBehavior("waves",
                            [](json const &p) { return std::make_unique<WavesBehavior>(p); });
    scenes.registerBehavior("loseWhenNoPlayers", [](json const &p) {
        return std::make_unique<LoseWhenNoPlayersBehavior>(p);
    });
    scenes.registerBehavior(
        "hideWorld", [&world](json const &) { return std::make_unique<HideWorldBehavior>(world); });
    scenes.registerBehavior("returnToLobby", [&lobby, roomId](json const &) {
        return std::make_unique<ReturnToLobbyBehavior>(lobby, roomId);
    });
}
