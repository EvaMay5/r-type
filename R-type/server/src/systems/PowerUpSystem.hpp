/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PowerUpSystem
*/

#ifndef POWERUPSYSTEM_HPP_
#define POWERUPSYSTEM_HPP_

#include <algorithm>
#include <optional>
#include <random>
#include <vector>
#include "Engine.hpp"
#include "GameServer.hpp"
#include "HitBox.hpp"
#include "ISystem.hpp"
#include "PlayerInput.hpp"
#include "PowerUp.hpp"
#include "Protocol.hpp"
#include "ShipUpgrades.hpp"
#include "Transform.hpp"

namespace rtype {
    class PowerUpSystem : public rengine::ISystem
    {
    public:
        static constexpr float DROP_CHANCE = 0.2f;
        static constexpr int MAX_EXTRA_SHOTS = 2;
        static constexpr int MAX_BONUS_DAMAGE = 2;
        static constexpr float SPEED_STEP = 0.75f;
        static constexpr float MAX_SHIP_SPEED = SHIP_SPEED + 3 * SPEED_STEP;

        explicit PowerUpSystem(GameServer &server) :
            _server(server)
        {}

        void operator()(rengine::Engine &e) override
        {
            dropPowerUps();
            collectPowerUps(e.getRegistry());
        }

    private:
        GameServer &_server;
        std::mt19937 _rng{std::random_device{}()};

        void dropPowerUps()
        {
            std::bernoulli_distribution drops(DROP_CHANCE);
            std::uniform_int_distribution<int> kinds(0, net::POWER_UP_KINDS - 1);

            for (auto const &site : _server.takeEnemyKillSites())
                if (drops(_rng))
                    _server.spawnPowerUp(static_cast<net::PowerUpKind>(kinds(_rng)), site);
        }

        void collectPowerUps(rengine::Registry &r)
        {
            auto const &powerUps = r.getComponents<PowerUp>();
            std::vector<std::size_t> collected;

            for (std::size_t i = 0; i < powerUps.size(); ++i) {
                if (!powerUps[i])
                    continue;
                auto const ship = touchingShip(r, i);
                if (!ship)
                    continue;
                apply(r, *ship, powerUps[i]->kind);
                collected.push_back(i);
            }
            for (auto entity : collected)
                _server.destroy(entity);
        }

        static std::optional<rengine::FloatRect> boundsOf(rengine::Registry &r, std::size_t entity)
        {
            auto const &hitboxes = r.getComponents<rengine::HitBox>();
            auto const &transforms = r.getComponents<rengine::Transform>();

            if (entity >= hitboxes.size() || entity >= transforms.size() || !hitboxes[entity] ||
                !transforms[entity])
                return std::nullopt;
            return hitboxes[entity]->boundsAt(transforms[entity]->position);
        }

        static std::optional<std::size_t> touchingShip(rengine::Registry &r, std::size_t powerUp)
        {
            auto const &upgrades = r.getComponents<ShipUpgrades>();
            auto const bounds = boundsOf(r, powerUp);

            if (!bounds)
                return std::nullopt;
            for (std::size_t ship = 0; ship < upgrades.size(); ++ship) {
                if (!upgrades[ship])
                    continue;
                auto const shipBounds = boundsOf(r, ship);
                if (shipBounds && bounds->intersects(*shipBounds))
                    return ship;
            }
            return std::nullopt;
        }

        static void apply(rengine::Registry &r, std::size_t ship, net::PowerUpKind kind)
        {
            auto &upgrades = r.getComponents<ShipUpgrades>()[ship];
            auto &inputs = r.getComponents<PlayerInput>();

            switch (kind) {
            case net::PowerUpKind::ExtraShot:
                upgrades->extraShots = std::min(upgrades->extraShots + 1, MAX_EXTRA_SHOTS);
                break;
            case net::PowerUpKind::Damage:
                upgrades->bonusDamage = std::min(upgrades->bonusDamage + 1, MAX_BONUS_DAMAGE);
                break;
            case net::PowerUpKind::Speed:
                if (ship < inputs.size() && inputs[ship])
                    inputs[ship]->speed =
                        std::min(inputs[ship]->speed + SPEED_STEP, MAX_SHIP_SPEED);
                break;
            }
        }
    };
}

#endif /* !POWERUPSYSTEM_HPP_ */
