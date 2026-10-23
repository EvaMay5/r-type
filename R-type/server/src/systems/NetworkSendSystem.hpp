/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkSendSystem
*/

#ifndef NETWORKSENDSYSTEM_HPP_
#define NETWORKSENDSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Server.hpp"

namespace rtype
{
    // Last PostUpdate system: timeouts, resends and acks, closes, then sends
    // everything queued this tick (snapshots included).
    class NetworkSendSystem : public rengine::ISystem
    {
    public:
        NetworkSendSystem(Server &server) : _server(server) {}
        ~NetworkSendSystem() = default;

        void operator()(rengine::Engine &) override
        {
            _server.flush(Server::Clock::now());
        }

    private:
        Server &_server;
    };
}

#endif /* !NETWORKSENDSYSTEM_HPP_ */
