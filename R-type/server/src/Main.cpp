/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <iostream>
#include <memory>
#include <string>
#include "Engine.hpp"
#include "NetworkManager.hpp"
#include "ScriptManager.hpp"
#include "GameServer.hpp"
#include "Lobby.hpp"
#include "Protocol.hpp"
#include "NetworkReceiveSystem.hpp"
#include "PlayerControlSystem.hpp"
#include "EnemySpawnSystem.hpp"
#include "SnapshotSystem.hpp"
#include "LevelLossSystem.hpp"
#include "ServerSystems.hpp"

int main(int ac, char **av)
{
    std::uint16_t port = rtype::net::DEFAULT_PORT;

    if (ac > 2) {
        std::cerr << "Usage: " << av[0] << " [port]" << std::endl;
        return 84;
    }
    if (ac == 2) {
        try {
            int value = std::stoi(av[1]);
            if (value <= 0 || value > 65535)
                throw std::out_of_range("port");
            port = static_cast<std::uint16_t>(value);
        } catch (std::exception const &) {
            std::cerr << "Invalid port: " << av[1] << std::endl;
            return 84;
        }
    }
    rengine::Engine engine({
        .tickRate = rtype::net::TICK_RATE,
        .worldSize = {rtype::net::WORLD_WIDTH, rtype::net::WORLD_HEIGHT},
    });
    auto &network = engine.addModule<rengine::NetworkManager>();
    auto &scripts = engine.addModule<rengine::ScriptManager>("assets/scripts");

    if (!network.host(port))
        return 84;
    std::cout << "[Server] listening on UDP port " << port << std::endl;

    rtype::GameServer server(engine);
    scripts.lua().set_function("SpawnEnemyMissile",
                               [&server](float x, float y, float vx, float vy) {
                                   return server.spawnEnemyMissile(x, y, vx, vy);
                               });
    if (!scripts.loadScript("enemy", "enemy.lua"))
        return 84;
    rtype::Lobby lobby(server);
    rtype::registerServerSystems(engine, server, lobby);

    engine.getRegistry().registerLevel([](rengine::Engine &engine) {}); // level 1 - 3 enemies
    engine.getRegistry().registerLevel([](rengine::Engine &engine) {}); // level 2 - 5 enemies
    engine.getRegistry().registerLevel(
        [](rengine::Engine &engine) {}); // level 3 - 7 enemies - mini boss
    engine.getRegistry().registerLevel([](rengine::Engine &engine) {}); // level 4 - 9 enemies
    engine.getRegistry().registerLevel(
        [](rengine::Engine &engine) {}); // level 5 - 11 enemies - boss
    engine.run();
    return 0;
}