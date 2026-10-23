/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** LobbySystem
*/

#ifndef LOBBYSYSTEM_HPP_
#define LOBBYSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameClient.hpp"

namespace rtype
{
    class LobbySystem : public rengine::ISystem
    {
    public:
        LobbySystem(GameClient &client) : _client(client) {}
        ~LobbySystem() = default;

        void operator()(rengine::Engine &) override
        {
            _client.updateLobby();
        }

    private:
        GameClient &_client;
    };
}

#endif /* !LOBBYSYSTEM_HPP_ */
