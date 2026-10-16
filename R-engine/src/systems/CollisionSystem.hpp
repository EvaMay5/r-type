/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** CollisionSystem
*/

#ifndef COLLISIONSYSTEM_HPP_
#define COLLISIONSYSTEM_HPP_

#include "Engine.hpp"
#include "ISystem.hpp"
#include "Transform.hpp"
#include "HitBox.hpp"
#include "CollisionEvent.hpp"

namespace rengine
{
    class CollisionSystem : public ISystem
    {
        public:
            CollisionSystem() = default;
            ~CollisionSystem() = default;

            void operator()(Engine &e) override
            {
                const auto &hitboxes = e.getRegistry().getComponents<HitBox>();

                for (std::size_t i = 0; i < hitboxes.size(); ++i)
                {
                    auto const &hitbox1 = hitboxes[i];
                    if (!hitbox1)
                        continue;
                    for (std::size_t j = i; j < hitboxes.size(); ++j)
                    {
                        auto const &hitbox2 = hitboxes[i];
                        if (!hitbox2)
                            continue;
                    }
                }
            }

        private:
            void check_collision(Engine &e, std::size_t i, std::size_t j,
                const std::optional<rengine::HitBox> &hitbox1,
                const std::optional<rengine::HitBox> &hitbox2)
            {
                const auto &transforms = e.getRegistry().getComponents<Transform>();
                if (i >= transforms.size() || j >= transforms.size())
                    return;
                const auto &t1 = transforms[i];
                const auto &t2 = transforms[j];
                if (!t1 || !t2)
                    return;
                hitbox1->shape->setPosition(t1->position);
                hitbox2->shape->setPosition(t2->position);
                if (hitbox1->shape->getGlobalBounds().intersects(hitbox2->shape->getGlobalBounds()))
                    e.getEventBus().publish<CollisionEvent>(CollisionEvent{.e1 = e.getRegistry().entityFromIndex(i),
                        .e2 = e.getRegistry().entityFromIndex(j)});
            }
    };

}

#endif /* !COLLISIONSYSTEM_HPP_ */
