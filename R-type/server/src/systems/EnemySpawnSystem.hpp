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
#include "LevelWon.hpp"
#include "LevelLost.hpp"
#include "LevelStart.hpp"
#include "DeathEvent.hpp"
#include "Team.hpp"

namespace rtype {
    class EnemySpawnSystem : public rengine::ISystem
    {
    public:
        static constexpr unsigned int SPAWN_INTERVAL = 90;
        static constexpr float ENEMY_SIZE = 36.f;

        EnemySpawnSystem(GameServer &server) :
            _server(server),
            _maxEnemiesCount(3),
            _nbEnemies(0),
            _lost(false)
        {
            _server.getEngine().getEventBus().subscribe<rengine::LevelWon>(
                [this](rengine::LevelWon const &e) {
                    _maxEnemiesCount += 2;
                    _nbEnemies = 0;
                });
            _server.getEngine().getEventBus().subscribe<rengine::LevelLost>(
                [this](rengine::LevelLost const &e) { _lost = true; });
            _server.getEngine().getEventBus().subscribe<rengine::LevelStart>(
                [this](rengine::LevelStart const &e) { _lost = false; });
        }
        ~EnemySpawnSystem() = default;

        void checkAllEnemiesDead()
        {
            if (_nbEnemies < _maxEnemiesCount)
                return;
            std::size_t count = 0;
            auto const &ids =
                _server.getEngine().getRegistry().getComponents<rengine::NetworkIdentity>();

            for (std::size_t i = 0; i < ids.size(); ++i) {
                if (ids[i] && ids[i]->type == static_cast<std::uint8_t>(net::EntityType::Enemy))
                    count++;
            }
            if (count == 0)
                _server.getEngine().getEventBus().publish<rengine::LevelWon>(rengine::LevelWon{});
        }

        void operator()(rengine::Engine &e) override
        {
            if (_lost)
                return;
            checkAllEnemiesDead();
            if (!_server.isPlaying()) {
                _ticks = SPAWN_INTERVAL;
                return;
            }
            despawnOffscreen(e);
            if (++_ticks < SPAWN_INTERVAL || _nbEnemies >= _maxEnemiesCount)
                return;
            _ticks = 0;
            float maxY = e.getConfig().worldSize.y - ENEMY_SIZE;
            std::uniform_real_distribution<float> y(0.f, maxY);
            _nbEnemies++;
            _server.spawnEnemy(e.getConfig().worldSize.x, y(_rng));
        }

    private:
        GameServer &_server;
        unsigned int _ticks = SPAWN_INTERVAL;
        std::mt19937 _rng{std::random_device{}()};
        std::size_t _maxEnemiesCount;
        std::size_t _nbEnemies;
        bool _lost;

        void despawnOffscreen(rengine::Engine &e)
        {
            auto const &ids = e.getRegistry().getComponents<rengine::NetworkIdentity>();
            auto &transforms = e.getRegistry().getComponents<rengine::Transform>();
            std::vector<std::size_t> gone;

            for (std::size_t i = 0; i < ids.size() && i < transforms.size(); ++i) {
                if (ids[i] && transforms[i] &&
                    ids[i]->type == static_cast<std::uint8_t>(net::EntityType::Enemy) &&
                    transforms[i]->position.x < -ENEMY_SIZE)
                    transforms[i]->position.x +=
                        _server.getEngine().getConfig().worldSize.x + ENEMY_SIZE;
            }
        }
    };
}

#endif /* !ENEMYSPAWNSYSTEM_HPP_ */
