/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** PositionSystem
*/

#ifndef POSITIONSYSTEM_HPP_
#define POSITIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "KeepInWindow.hpp"
#include "HitBox.hpp"
#include "KillWhenOutOfWindow.hpp"
#include "DeathEvent.hpp"

namespace rengine
{
    // Moves entities by their velocity, then applies the world bounds
    // (EngineConfig::worldSize) to KeepInWindow / KillWhenOutOfWindow entities.
    class PositionSystem : public ISystem
    {
    public:
        PositionSystem() = default;
        ~PositionSystem() = default;

        void operator()(Engine &e) override
        {
            auto &r = e.getRegistry();
            auto &transforms = r.getComponents<Transform>();
            auto const &velocities = r.getComponents<Velocity>();
            auto const &keeps = r.getComponents<KeepInWindow>();
            auto const &kills = r.getComponents<KillWhenOutOfWindow>();
            auto const &hitboxes = r.getComponents<HitBox>();
            Vector2f const world = e.getConfig().worldSize;

            for (std::size_t i = 0; i < transforms.size(); ++i)
            {
                auto &transform = transforms[i];
                if (!transform)
                    continue;
                if (i < velocities.size() && velocities[i]) {
                    transform->position.x += velocities[i]->x;
                    transform->position.y += velocities[i]->y;
                }
                if (i >= hitboxes.size() || !hitboxes[i])
                    continue;
                FloatRect bounds = hitboxes[i]->boundsAt(transform->position);
                if (i < keeps.size() && keeps[i])
                    clampInside(*transform, bounds, world);
                if (i < kills.size() && kills[i] && isOutside(bounds, world, kills[i]->margin))
                    e.getEventBus().publish(DeathEvent{.entity = r.entityFromIndex(i)});
            }
        }

    private:
        static void clampInside(Transform &transform, FloatRect const &bounds, Vector2f world)
        {
            if (bounds.left() < 0)
                transform.position.x -= bounds.left();
            else if (bounds.right() > world.x)
                transform.position.x -= bounds.right() - world.x;
            if (bounds.top() < 0)
                transform.position.y -= bounds.top();
            else if (bounds.bottom() > world.y)
                transform.position.y -= bounds.bottom() - world.y;
        }

        static bool isOutside(FloatRect const &bounds, Vector2f world, float margin)
        {
            return bounds.right() < -margin || bounds.left() > world.x + margin
                || bounds.bottom() < -margin || bounds.top() > world.y + margin;
        }
    };
}

#endif /* !POSITIONSYSTEM_HPP_ */
