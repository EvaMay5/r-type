/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EnemySpawnSystem
*/

#ifndef ENEMYSPAWNSYSTEM_HPP_
#define ENEMYSPAWNSYSTEM_HPP_

#include <algorithm>
#include <random>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Game.hpp"
#include "GameConstants.hpp"
#include "Protocol.hpp"

namespace rtype
{
    class EnemySpawnSystem : public rengine::ISystem
    {
    public:
        static constexpr float LANE_MARGIN = 60.f;

        EnemySpawnSystem(Game &game) : _game(game) {}
        ~EnemySpawnSystem() = default;

        void operator()(rengine::Engine &) override
        {
            if (!_game.waveDue())
                return;
            std::uint32_t const wave = _game.startWave();
            std::uniform_real_distribution<float> lane(LANE_MARGIN, rtnp::PLAYFIELD_HEIGHT - LANE_MARGIN - FLYER_H);
            std::uint32_t const count = std::min<std::uint32_t>(2 + wave, 10);
            float const speed = 3.f + 0.4f * static_cast<float>(wave);

            for (std::uint32_t i = 0; i < count; ++i)
                _game.spawnFlyer(rtnp::PLAYFIELD_WIDTH + 40.f + static_cast<float>(i % 5) * 120.f, lane(_rng), speed);
        }

    private:
        Game &_game;
        std::mt19937 _rng{std::random_device{}()};
    };
}

#endif /* !ENEMYSPAWNSYSTEM_HPP_ */
