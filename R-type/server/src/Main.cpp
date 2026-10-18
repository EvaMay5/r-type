/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <csignal>
#include <iostream>
#include <string>
#include "Engine.hpp"
#include "ServerGame.hpp"
#include "Shared.hpp"

namespace
{
    rengine::Engine *g_engine = nullptr;

    void onSignal(int)
    {
        if (g_engine)
            g_engine->quit();
    }

    bool parsePort(char const *arg, std::uint16_t &port)
    {
        try {
            int const value = std::stoi(arg);
            if (value < 1 || value > 65535)
                return false;
            port = static_cast<std::uint16_t>(value);
            return true;
        } catch (std::exception const &) {
            return false;
        }
    }
}

int main(int ac, char **av)
{
    std::uint16_t port = rtype::DEFAULT_PORT;

    if (ac > 2 || (ac == 2 && !parsePort(av[1], port))) {
        std::cerr << "Usage: " << av[0] << " [port]   (default " << rtype::DEFAULT_PORT << ")" << std::endl;
        return 84;
    }
    rengine::Engine engine({.tickRate = 60, .headless = true, .worldSize = rtype::WORLD_SIZE, .gameId = rtype::GAME_ID});
    rtype::registerShared(engine);
    rtype::ServerGame game(engine);

    if (!engine.getNetServer().listen(port, rtype::MAX_PLAYERS))
        return 84;
    g_engine = &engine;
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    engine.run([&game](rengine::Engine &) { game.update(); });
    g_engine = nullptr;
    std::cout << "Server stopped." << std::endl;
    return 0;
}
