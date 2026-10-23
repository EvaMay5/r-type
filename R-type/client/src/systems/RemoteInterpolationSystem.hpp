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
#include "WorldMirror.hpp"

namespace rtype
{
    class RemoteInterpolationSystem : public rengine::ISystem
    {
    public:
        RemoteInterpolationSystem(WorldMirror &world) : _world(world) {}
        ~RemoteInterpolationSystem() = default;

        void operator()(rengine::Engine &) override
        {
            _world.updateRemotes(_clock.restart().asSeconds());
        }

    private:
        WorldMirror &_world;
        sf::Clock _clock;
    };
}

#endif /* !REMOTEINTERPOLATIONSYSTEM_HPP_ */
