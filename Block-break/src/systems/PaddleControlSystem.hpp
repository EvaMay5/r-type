/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** PaddleControlSystem
*/

#ifndef BLOCKBREAK_PADDLECONTROLSYSTEM_HPP_
#define BLOCKBREAK_PADDLECONTROLSYSTEM_HPP_

#include "Engine.hpp"
#include "ISystem.hpp"
#include "InputManager.hpp"
#include "Velocity.hpp"
#include "Paddle.hpp"

namespace blockbreak {
    // Left/right only: the engine's PositionSystem moves it, KeepInWindow keeps it on screen.
    class PaddleControlSystem : public rengine::ISystem
    {
    public:
        void operator()(rengine::Engine &e) override
        {
            using Key = rengine::InputManager::Key;
            auto const &input = e.getModule<rengine::InputManager>();
            auto const &paddles = e.getRegistry().getComponents<Paddle>();
            auto &velocities = e.getRegistry().getComponents<rengine::Velocity>();

            float direction = 0.f;
            if (input.isKeyDown(Key::Left) || input.isKeyDown(Key::Q) || input.isKeyDown(Key::A))
                direction -= 1.f;
            if (input.isKeyDown(Key::Right) || input.isKeyDown(Key::D))
                direction += 1.f;

            for (std::size_t i = 0; i < paddles.size() && i < velocities.size(); ++i) {
                if (paddles[i] && velocities[i]) {
                    velocities[i]->x = direction * paddles[i]->speed;
                    velocities[i]->y = 0.f;
                }
            }
        }
    };
}

#endif /* !BLOCKBREAK_PADDLECONTROLSYSTEM_HPP_ */
