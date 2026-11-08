/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PlayerControlSystem
*/

#ifndef PLAYERCONTROLSYSTEM_HPP_
#define PLAYERCONTROLSYSTEM_HPP_

#include <vector>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "GameServer.hpp"
#include "PlayerInput.hpp"
#include "Protocol.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace rtype {
    class PlayerControlSystem : public rengine::ISystem
    {
    public:
        static constexpr float MISSILE_OFFSET_X = 33.f;
        static constexpr float MISSILE_OFFSET_Y = 8.f;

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
            std::vector<rengine::Vector2f> shots;

            for (std::size_t i = 0; i < inputs.size() && i < velocities.size(); ++i) {
                auto &input = inputs[i];
                auto &velocity = velocities[i];
                if (!input || !velocity)
                    continue;
                if (_server.isWorldHidden()) {
                    input->queue.clear();
                    input->keys = 0;
                    input->shootPressed = false;
                    velocity->x = 0;
                    velocity->y = 0;
                    continue;
                }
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
                if (input->shootPressed && i < transforms.size() && transforms[i])
                    shots.push_back(transforms[i]->position);
                input->shootPressed = false;
            }
            for (auto const &pos : shots)
                _server.spawnMissile(pos.x + MISSILE_OFFSET_X, pos.y + MISSILE_OFFSET_Y);
        }

    private:
        GameServer &_server;
    };
}

#endif /* !PLAYERCONTROLSYSTEM_HPP_ */
