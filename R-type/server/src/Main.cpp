/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** main
*/

#include <csignal>
#include <iostream>
#include <string>
#include "Server.hpp"

namespace
{
    constexpr std::uint16_t DEFAULT_PORT = 4242;

    void onSignal(int)
    {
        rtype::Server::requestStop();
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
    std::uint16_t port = DEFAULT_PORT;

    if (ac > 2 || (ac == 2 && !parsePort(av[1], port))) {
        std::cerr << "Usage: " << av[0] << " [port]   (default " << DEFAULT_PORT << ")" << std::endl;
        return 84;
    }
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    rtype::Server server(port);
    return server.run() ? 0 : 84;
}
