/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <iostream>
#include <string>
#include "Engine.hpp"
#include "GameServer.hpp"
#include "Protocol.hpp"

namespace
{
    std::optional<std::uint16_t> parsePort(std::string const &arg)
    {
        try {
            std::size_t end = 0;
            int port = std::stoi(arg, &end);
            if (end == arg.size() && port > 0 && port <= 65535)
                return static_cast<std::uint16_t>(port);
        } catch (std::exception const &) {
        }
        return std::nullopt;
    }
}

int main(int ac, char **av)
{
    std::optional<std::uint16_t> port = rtype::protocol::DEFAULT_PORT;

    if (ac > 2 || (ac == 2 && std::string(av[1]) == "-h")) {
        std::cout << "USAGE: " << av[0] << " [port]" << std::endl;
        return ac > 2 ? 84 : 0;
    }
    if (ac == 2)
        port = parsePort(av[1]);
    if (!port) {
        std::cerr << "Invalid port: " << av[1] << std::endl;
        return 84;
    }

    // The engine always opens a window: the server one shows nothing, the
    // world is only drawn by the clients. It must keep the game size, since
    // KeepInWindow and KillWhenOutOfWindow use the window bounds.
    // No vsync: it ties the tick to the screen, and the compositor slows a
    // hidden window down to 1 frame per second. The tickRate limit (60) does not.
    rengine::Engine engine({.title = "R-Type Server", .width = 800, .height = 450, .vsync = false});
    rtype::GameServer server(engine);

    if (!server.start(*port))
        return 84;
    engine.run([&server](rengine::Engine &) { server.update(); });
    return 0;
}
