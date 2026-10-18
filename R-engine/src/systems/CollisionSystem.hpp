/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** CollisionSystem
*/

#ifndef COLLISIONSYSTEM_HPP_
#define COLLISIONSYSTEM_HPP_

#include <vector>
#include "Engine.hpp"
#include "ISystem.hpp"
#include "Transform.hpp"
#include "HitBox.hpp"
#include "CollisionEvent.hpp"

namespace rengine
{
    // Publishes a CollisionEvent for every pair of overlapping hitboxes.
    class CollisionSystem : public ISystem
    {
        public:
            CollisionSystem() = default;
            ~CollisionSystem() = default;

            void operator()(Engine &e) override
            {
                auto &r = e.getRegistry();
                auto const &hitboxes = r.getComponents<HitBox>();
                auto const &transforms = r.getComponents<Transform>();

                _boxes.clear();
                for (std::size_t i = 0; i < hitboxes.size() && i < transforms.size(); ++i)
                    if (hitboxes[i] && transforms[i])
                        _boxes.push_back({i, hitboxes[i]->bounds(transforms[i]->position)});
                for (std::size_t a = 0; a < _boxes.size(); ++a)
                    for (std::size_t b = a + 1; b < _boxes.size(); ++b)
                        if (_boxes[a].bounds.findIntersection(_boxes[b].bounds))
                            e.getEventBus().publish(CollisionEvent{
                                .e1 = r.entityFromIndex(_boxes[a].index),
                                .e2 = r.entityFromIndex(_boxes[b].index)});
            }

        private:
            struct Box {
                std::size_t index;
                sf::FloatRect bounds;
            };
            std::vector<Box> _boxes;
    };

}

#endif /* !COLLISIONSYSTEM_HPP_ */
