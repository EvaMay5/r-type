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
#include "NetComponents.hpp"

namespace rengine
{
    // Moves entities by their velocity (pixels per tick), then applies the
    // world bounds (EngineConfig::worldSize) to KeepInWindow and
    // KillWhenOutOfWindow entities. Entities driven by snapshots
    // (Interpolation, client side) are left to the InterpolationSystem.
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
            auto const &interpolated = r.getComponents<Interpolation>();
            auto const &keeps = r.getComponents<KeepInWindow>();
            auto const &kills = r.getComponents<KillWhenOutOfWindow>();
            auto const &hitboxes = r.getComponents<HitBox>();
            sf::Vector2f const world = e.getConfig().worldSize;

            for (std::size_t i = 0; i < transforms.size(); ++i)
            {
                auto &transform = transforms[i];
                if (!transform || (i < interpolated.size() && interpolated[i]))
                    continue;
                if (i < velocities.size() && velocities[i])
                {
                    transform->position.x += velocities[i]->x;
                    transform->position.y += velocities[i]->y;
                }
                if (i >= hitboxes.size() || !hitboxes[i])
                    continue;
                sf::FloatRect const box = hitboxes[i]->bounds(transform->position);
                if (i < keeps.size() && keeps[i])
                    keepInside(*transform, box, world);
                if (i < kills.size() && kills[i] && isOutside(box, world, kills[i]->margin))
                    r.markForDestroy(r.entityFromIndex(i));
            }
        }

    private:
        static void keepInside(Transform &transform, sf::FloatRect const &box, sf::Vector2f world)
        {
            if (box.position.x < 0)
                transform.position.x -= box.position.x;
            else if (box.position.x + box.size.x > world.x)
                transform.position.x -= box.position.x + box.size.x - world.x;
            if (box.position.y < 0)
                transform.position.y -= box.position.y;
            else if (box.position.y + box.size.y > world.y)
                transform.position.y -= box.position.y + box.size.y - world.y;
        }

        static bool isOutside(sf::FloatRect const &box, sf::Vector2f world, float margin)
        {
            return box.position.x + box.size.x < -margin || box.position.x > world.x + margin
                || box.position.y + box.size.y < -margin || box.position.y > world.y + margin;
        }
    };
}

#endif /* !POSITIONSYSTEM_HPP_ */
