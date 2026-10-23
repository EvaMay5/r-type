/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EnemySpawnSystem
*/

#ifndef ENEMYSPAWNSYSTEM_HPP_
#define ENEMYSPAWNSYSTEM_HPP_

#include <random>
#include <vector>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "NetworkIdentity.hpp"
#include "Protocol.hpp"
#include "Transform.hpp"

namespace rtype
{
    class EnemySpawnSystem : public rengine::ISystem
    {
    public:
        static constexpr unsigned int SPAWN_INTERVAL = 90;
        static constexpr float ENEMY_SIZE = 36.f;

        EnemySpawnSystem(GameServer &server) : _server(server) {}
        ~EnemySpawnSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            if (!_server.isPlaying()) {
                _ticks = SPAWN_INTERVAL;
                return;
            }
            despawnOffscreen(e);
            if (++_ticks < SPAWN_INTERVAL)
                return;
            _ticks = 0;
            float maxY = e.getConfig().worldSize.y - ENEMY_SIZE;
            std::uniform_real_distribution<float> y(0.f, maxY);
            _server.spawnEnemy(e.getConfig().worldSize.x, y(_rng));
        }

    private:
        GameServer &_server;
        unsigned int _ticks = SPAWN_INTERVAL;
        std::mt19937 _rng{std::random_device{}()};

        void despawnOffscreen(rengine::Engine &e)
        {
            auto const &ids = e.getRegistry().getComponents<rengine::NetworkIdentity>();
            auto const &transforms = e.getRegistry().getComponents<rengine::Transform>();
            std::vector<std::size_t> gone;

            for (std::size_t i = 0; i < ids.size() && i < transforms.size(); ++i) {
                if (ids[i] && transforms[i] && ids[i]->type == static_cast<std::uint8_t>(net::EntityType::Enemy)
                    && transforms[i]->position.x < -ENEMY_SIZE)
                    gone.push_back(i);
            }
            for (auto i : gone)
                _server.destroy(i);
        }
    };
}

#endif /* !ENEMYSPAWNSYSTEM_HPP_ */
