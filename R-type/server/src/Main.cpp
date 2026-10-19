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
#include "GameServer.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"
#include "NetworkReceiveSystem.hpp"
#include "PlayerControlSystem.hpp"
#include "EnemySpawnSystem.hpp"
#include "SnapshotSystem.hpp"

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

    // Same play area as the client: positions are computed here, only drawn there
    rengine::Engine engine({
        .title = "R-Type server",
        .width = 800,
        .height = 450,
        .tickRate = rtype::net::TICK_RATE,
        .headless = true,
    });
    engine.getRegistry().registerComponent<rtype::PlayerInput>();

    if (!engine.getNetworkManager().host(port))
        return 84;
    std::cout << "[Server] listening on UDP port " << port << std::endl;

    rtype::GameServer server(engine);

    // Tick: receive -> apply inputs -> physics (engine Update) -> spawn/despawn -> snapshot
    using rengine::SystemStage;
    engine.registerSystem(std::make_unique<rtype::NetworkReceiveSystem>(server), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::PlayerControlSystem>(server), SystemStage::PreUpdate);
    engine.registerSystem(std::make_unique<rtype::EnemySpawnSystem>(server), SystemStage::PostUpdate);
    engine.registerSystem(std::make_unique<rtype::SnapshotSystem>(server), SystemStage::PostUpdate);

    engine.run();
    return 0;
}
