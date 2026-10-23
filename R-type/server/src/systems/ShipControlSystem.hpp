/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipControlSystem
*/

#ifndef SHIPCONTROLSYSTEM_HPP_
#define SHIPCONTROLSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Protocol.hpp"
#include "GameConstants.hpp"
#include "ShipMovement.hpp"
#include "PlayerShip.hpp"
#include "ShipControl.hpp"
#include "FireRequest.hpp"

namespace rtype
{
    // Turns the buttons of each ship into a velocity, and holding FIRE into
    // a FireRequest every FIRE_COOLDOWN ticks. Replaces the engine's local
    // keyboard ControlSystem on the server. Run by Game::update(), before the
    // engine's PositionSystem: a ship moves on the tick its input is applied.
    class ShipControlSystem : public rengine::ISystem
    {
    public:
        static constexpr int FIRE_COOLDOWN = 10;

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &controls = r.getComponents<ShipControl>();
            auto const &ships = r.getComponents<PlayerShip>();
            auto &velocities = r.getComponents<rengine::Velocity>();
            auto const &transforms = r.getComponents<rengine::Transform>();

            for (std::size_t i = 0; i < controls.size() && i < ships.size() && i < velocities.size(); ++i)
            {
                auto &control = controls[i];
                if (!control || !ships[i] || !velocities[i])
                    continue;
                std::uint8_t const b = control->buttons;
                rengine::Vector2f const direction = shipDirection(b);
                velocities[i]->x = direction.x * control->speed;
                velocities[i]->y = direction.y * control->speed;

                if (control->fireCooldown > 0)
                    --control->fireCooldown;
                if ((b & rtnp::Buttons::FIRE) && control->fireCooldown == 0 && i < transforms.size() && transforms[i]) {
                    control->fireCooldown = FIRE_COOLDOWN;
                    auto const &pos = transforms[i]->position;
                    e.getEventBus().publish(FireRequest{
                        .slot = ships[i]->slot,
                        .muzzle = {pos.x + SHIP_W, pos.y + (SHIP_H - SHOT_H) / 2.f}});
                }
            }
        }
    };
}

#endif /* !SHIPCONTROLSYSTEM_HPP_ */
