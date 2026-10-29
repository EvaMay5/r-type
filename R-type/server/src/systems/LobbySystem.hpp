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
#include "Lobby.hpp"

namespace rtype
{
    class LobbySystem : public rengine::ISystem
    {
    public:
        LobbySystem(Lobby &lobby) : _lobby(lobby) {}
        ~LobbySystem() = default;

        void operator()(rengine::Engine &) override
        {
            _lobby.update();
        }

    private:
        Lobby &_lobby;
    };
}

#endif /* !LOBBYSYSTEM_HPP_ */
