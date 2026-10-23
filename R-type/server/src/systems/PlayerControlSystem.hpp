/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PlayerControlSystem
*/

#ifndef PLAYERCONTROLSYSTEM_HPP_
#define PLAYERCONTROLSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Protocol.hpp"
#include "GameConstants.hpp"
#include "Movement.hpp"
#include "PlayerShip.hpp"
#include "PlayerInput.hpp"
#include "FireRequest.hpp"

namespace rtype
{
    class PlayerControlSystem : public rengine::ISystem
    {
    public:
        static constexpr int FIRE_COOLDOWN = 10;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &inputs = r.getComponents<PlayerInput>();
            auto const &ships = r.getComponents<PlayerShip>();
            auto &velocities = r.getComponents<rengine::Velocity>();
            auto const &transforms = r.getComponents<rengine::Transform>();

            for (std::size_t i = 0; i < inputs.size() && i < ships.size() && i < velocities.size(); ++i) {
                auto &input = inputs[i];
                auto &velocity = velocities[i];
                if (!input || !ships[i] || !velocity)
                    continue;
                if (!input->queue.empty()) {
                    input->keys = input->queue.front().buttons;
                    input->lastApplied = input->queue.front().inputSeq;
                    input->queue.pop_front();
                }
                rengine::Vector2f const direction = shipDirection(input->keys);
                velocity->x = direction.x * input->speed;
                velocity->y = direction.y * input->speed;

                if (input->fireCooldown > 0)
                    --input->fireCooldown;
                if ((input->keys & rtnp::Buttons::FIRE) && input->fireCooldown == 0 && i < transforms.size() && transforms[i]) {
                    input->fireCooldown = FIRE_COOLDOWN;
                    auto const &pos = transforms[i]->position;
                    e.getEventBus().publish(FireRequest{
                        .slot = ships[i]->slot,
                        .muzzle = {pos.x + SHIP_W, pos.y + (SHIP_H - SHOT_H) / 2.f}});
                }
            }
        }
    };
}

#endif /* !PLAYERCONTROLSYSTEM_HPP_ */
