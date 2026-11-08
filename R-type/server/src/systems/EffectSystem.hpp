/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EffectSystem
*/

#ifndef EFFECTSYSTEM_HPP_
#define EFFECTSYSTEM_HPP_

#include <vector>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "Lifetime.hpp"

namespace rtype {
    // Spawns the explosions scheduled by the server and destroys effects whose time is up.
    class EffectSystem : public rengine::ISystem
    {
    public:
        explicit EffectSystem(GameServer &server) :
            _server(server)
        {}

        void operator()(rengine::Engine &e) override
        {
            auto &lifetimes = e.getRegistry().getComponents<Lifetime>();
            std::vector<std::size_t> expired;

            for (std::size_t i = 0; i < lifetimes.size(); ++i)
                if (lifetimes[i] && --lifetimes[i]->ticks <= 0)
                    expired.push_back(i);
            for (auto const entity : expired)
                _server.destroy(entity);
            _server.updateScheduledEffects();
        }

    private:
        GameServer &_server;
    };
}

#endif /* !EFFECTSYSTEM_HPP_ */
