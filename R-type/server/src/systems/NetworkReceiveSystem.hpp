/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkReceiveSystem
*/

#ifndef NETWORKRECEIVESYSTEM_HPP_
#define NETWORKRECEIVESYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Server.hpp"

namespace rtype
{
    // PreUpdate: validates the datagrams received (handshakes, sessions) and
    // delivers their messages to the lobby and the game (inputs -> PlayerInput).
    class NetworkReceiveSystem : public rengine::ISystem
    {
    public:
        NetworkReceiveSystem(Server &server) : _server(server) {}
        ~NetworkReceiveSystem() = default;

        void operator()(rengine::Engine &) override
        {
            auto const now = Server::Clock::now();

            _server.receive(now);
            _server.deliver(now);
        }

    private:
        Server &_server;
    };
}

#endif /* !NETWORKRECEIVESYSTEM_HPP_ */
