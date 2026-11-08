/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PlayerControlSystem
*/

#ifndef PLAYERCONTROLSYSTEM_HPP_
#define PLAYERCONTROLSYSTEM_HPP_

#include <cstdint>
#include <vector>
#include "ISystem.hpp"
#include "Charge.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "NetState.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"
#include "ShipUpgrades.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace rtype {
    class PlayerControlSystem : public rengine::ISystem
    {
    public:
        static constexpr float MISSILE_OFFSET_X = 33.f;
        static constexpr float MISSILE_OFFSET_Y = 8.f;
        static constexpr float BEAM_CENTER_Y = 9.f;
        static constexpr float MISSILE_SPACING = 8.f;

        PlayerControlSystem(GameServer &server) :
            _server(server)
        {}
        ~PlayerControlSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &inputs = r.getComponents<PlayerInput>();
            auto &velocities = r.getComponents<rengine::Velocity>();
            auto const &transforms = r.getComponents<rengine::Transform>();
            auto &states = r.getComponents<NetState>();
            auto const &upgrades = r.getComponents<ShipUpgrades>();
            std::vector<Shot> shots;
            std::vector<Shot> chargedShots;

            for (std::size_t i = 0; i < inputs.size() && i < velocities.size(); ++i) {
                auto &input = inputs[i];
                auto &velocity = velocities[i];
                if (!input || !velocity)
                    continue;
                if (_server.isWorldHidden()) {
                    input->queue.clear();
                    input->keys = 0;
                    input->shootPressed = false;
                    input->chargeTicks = 0;
                    setChargeState(states, i, 0);
                    velocity->x = 0;
                    velocity->y = 0;
                    continue;
                }
                bool const wasHolding = input->keys & net::Shoot;
                if (!input->queue.empty()) {
                    auto [sequence, keys] = input->queue.front();
                    input->queue.pop_front();
                    if ((keys & net::Shoot) && !(input->keys & net::Shoot))
                        input->shootPressed = true;
                    input->keys = keys;
                    input->lastApplied = sequence;
                }
                float vx = 0, vy = 0;
                if (input->keys & net::Left)
                    vx -= 1;
                if (input->keys & net::Right)
                    vx += 1;
                if (input->keys & net::Up)
                    vy -= 1;
                if (input->keys & net::Down)
                    vy += 1;
                velocity->x = vx * input->speed;
                velocity->y = vy * input->speed;
                bool const hasPosition = i < transforms.size() && transforms[i];
                ShipUpgrades const shipUpgrades =
                    i < upgrades.size() && upgrades[i] ? *upgrades[i] : ShipUpgrades{};
                if (input->shootPressed && hasPosition)
                    shots.push_back({transforms[i]->position, shipUpgrades});
                input->shootPressed = false;
                if (input->keys & net::Shoot) {
                    input->chargeTicks = std::min(input->chargeTicks + 1, charge::FULL_TICKS);
                } else {
                    std::uint8_t const level = charge::levelFor(input->chargeTicks);
                    if (wasHolding && level > 0 && hasPosition)
                        chargedShots.push_back({transforms[i]->position, shipUpgrades, level});
                    input->chargeTicks = 0;
                }
                setChargeState(states, i, charge::levelFor(input->chargeTicks));
            }
            for (auto const &shot : shots)
                fireMissiles(shot);
            for (auto const &shot : chargedShots)
                _server.spawnChargedMissile(shot.position.x + MISSILE_OFFSET_X,
                                            shot.position.y + BEAM_CENTER_Y, shot.level,
                                            shot.upgrades.bonusDamage);
        }

    private:
        struct Shot
        {
            rengine::Vector2f position;
            ShipUpgrades upgrades;
            std::uint8_t level = 0;
        };

        GameServer &_server;

        void fireMissiles(Shot const &shot)
        {
            int const count = 1 + shot.upgrades.extraShots;

            for (int n = 0; n < count; ++n) {
                float const offset = (n - (count - 1) / 2.f) * MISSILE_SPACING;
                _server.spawnMissile(shot.position.x + MISSILE_OFFSET_X,
                                     shot.position.y + MISSILE_OFFSET_Y + offset,
                                     1 + shot.upgrades.bonusDamage);
            }
        }

        static void setChargeState(rengine::SparseArray<NetState> &states, std::size_t i,
                                   std::uint8_t level)
        {
            if (i < states.size() && states[i])
                states[i]->value = level;
        }
    };
}

#endif /* !PLAYERCONTROLSYSTEM_HPP_ */
