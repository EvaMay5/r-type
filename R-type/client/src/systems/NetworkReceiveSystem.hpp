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
#include "Client.hpp"

namespace rtype
{
    class NetworkReceiveSystem : public rengine::ISystem
    {
    public:
        NetworkReceiveSystem(Client &client) : _client(client) {}
        ~NetworkReceiveSystem() = default;

        void operator()(rengine::Engine &) override
        {
            _client.receive();
        }

    private:
        Client &_client;
    };
}

#endif /* !NETWORKRECEIVESYSTEM_HPP_ */
