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
                auto &hitboxes = e.getRegistry().getComponents<HitBox>();

                for (std::size_t i = 0; i < hitboxes.size(); ++i)
                {
                    auto &hitbox1 = hitboxes[i];
                    if (!hitbox1)
                        continue;
                    for (std::size_t j = i + 1; j < hitboxes.size(); ++j)
                    {
                        auto &hitbox2 = hitboxes[j];
                        if (!hitbox2)
                            continue;
                        check_collision(e, i, j, hitbox1, hitbox2);
                    }
                }
            }

        private:
            void check_collision(Engine &e, std::size_t i, std::size_t j,
                std::optional<rengine::HitBox> &hitbox1,
                std::optional<rengine::HitBox> &hitbox2)
            {
                const auto &transforms = e.getRegistry().getComponents<Transform>();
                if (i >= transforms.size() || j >= transforms.size())
                    return;
                const auto &t1 = transforms[i];
                const auto &t2 = transforms[j];
                if (!t1 || !t2)
                    return;
                std::visit([&](auto &s) { s.setPosition(t1->position); }, hitbox1->shape);
                std::visit([&](auto &s) { s.setPosition(t2->position); }, hitbox2->shape);
                auto bounds1 = std::visit([](const auto &s) { return s.getGlobalBounds(); }, hitbox1->shape);
                auto bounds2 = std::visit([](const auto &s) { return s.getGlobalBounds(); }, hitbox2->shape);
                if (bounds1.findIntersection(bounds2))
                    e.getEventBus().publish<CollisionEvent>(CollisionEvent{.e1 = e.getRegistry().entityFromIndex(i),
                        .e2 = e.getRegistry().entityFromIndex(j)});
            }
    };

}

#endif /* !COLLISIONSYSTEM_HPP_ */
