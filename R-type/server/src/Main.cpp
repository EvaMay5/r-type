/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include "Engine.hpp"
#include "NetworkManager.hpp"
#include "GameServer.hpp"
#include "Lobby.hpp"
#include "Protocol.hpp"
#include "ServerSystems.hpp"
#include "World.hpp"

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

    if (!network.host(port))
        return 84;
    std::cout << "[Server] listening on UDP port " << port << std::endl;

    rtype::GameServer server(engine);
    rtype::Lobby lobby(server);
    try {
        rtype::World check(server, lobby, 0);
    } catch (std::exception const &e) {
        std::cerr << "[Server] " << e.what() << std::endl;
        return 84;
    }
    rtype::registerServerSystems(engine, server, lobby);
    engine.run();
    return 0;
}