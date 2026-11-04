/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** RemoteInterpolationSystem
*/

#ifndef REMOTEINTERPOLATIONSYSTEM_HPP_
#define REMOTEINTERPOLATIONSYSTEM_HPP_

#include <SFML/System/Clock.hpp>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameClient.hpp"

namespace rtype {
    class RemoteInterpolationSystem : public rengine::ISystem
    {
    public:
        RemoteInterpolationSystem(GameClient &client) :
            _client(client)
        {}
        ~RemoteInterpolationSystem() = default;

        void operator()(rengine::Engine &) override
        {
            _client.updateRemotes(_clock.restart().asSeconds());
        }

    private:
        GameClient &_client;
        sf::Clock _clock;
    };
}

#endif /* !REMOTEINTERPOLATIONSYSTEM_HPP_ */
