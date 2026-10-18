/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EnemySystem
*/

#ifndef ENEMYSYSTEM_HPP_
#define ENEMYSYSTEM_HPP_

#include <random>
#include <vector>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "EnemyGun.hpp"
#include "NetComponents.hpp"
#include "Spawner.hpp"
#include "Transform.hpp"

namespace rtype
{
    // Spawns Bydos at random heights on the right of the screen while
    // players are connected, and makes them shoot at random intervals.
    class EnemySystem : public rengine::ISystem
    {
    public:
        static constexpr std::size_t MAX_ENEMIES = 12;

        void operator()(rengine::Engine &e) override
        {
            spawnWaves(e);
            shoot(e);
        }

    private:
        std::mt19937 _rng{std::random_device{}()};
        int _ticksToSpawn = 60;

        int random(int min, int max) { return std::uniform_int_distribution<int>(min, max)(_rng); }

        void spawnWaves(rengine::Engine &e)
        {
            if (e.getNetServer().peers().empty() || --_ticksToSpawn > 0)
                return;
            _ticksToSpawn = random(30, 90);
            auto const &guns = e.getRegistry().getComponents<EnemyGun>();
            std::size_t count = 0;
            for (auto const &gun : guns)
                count += gun.has_value();
            if (count >= MAX_ENEMIES)
                return;
            auto const world = e.getConfig().worldSize;
            spawn::enemy(e, {world.x + 10.f, static_cast<float>(random(10, static_cast<int>(world.y) - 46))},
                2.f + random(0, 15) / 10.f);
        }

        void shoot(rengine::Engine &e)
        {
            auto &r = e.getRegistry();
            auto &guns = r.getComponents<EnemyGun>();
            auto const &transforms = r.getComponents<rengine::Transform>();
            float const width = e.getConfig().worldSize.x;
            std::vector<sf::Vector2f> shots;

            for (std::size_t i = 0; i < guns.size() && i < transforms.size(); ++i) {
                if (!guns[i] || !transforms[i] || --guns[i]->ticksLeft > 0)
                    continue;
                guns[i]->ticksLeft = random(90, 200);
                // Only shoot when visible.
                if (transforms[i]->position.x < width)
                    shots.push_back(transforms[i]->position + sf::Vector2f{0.f, 16.f});
            }
            for (auto const &position : shots)
                spawn::enemyMissile(e, position);
        }
    };
}

#endif /* !ENEMYSYSTEM_HPP_ */
