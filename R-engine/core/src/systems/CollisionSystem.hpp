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
                {
                    if (hitboxes[i] && transforms[i])
                        _boxes.emplace_back(i, hitboxes[i]->boundsAt(transforms[i]->position));
                }
                for (std::size_t a = 0; a < _boxes.size(); ++a)
                {
                    for (std::size_t b = a + 1; b < _boxes.size(); ++b)
                    {
                        if (_boxes[a].second.intersects(_boxes[b].second))
                            e.getEventBus().publish(CollisionEvent{.e1 = r.entityFromIndex(_boxes[a].first),
                                .e2 = r.entityFromIndex(_boxes[b].first)});
                    }
                }
            }

        private:
            std::vector<std::pair<std::size_t, FloatRect>> _boxes;
    };

}

#endif /* !COLLISIONSYSTEM_HPP_ */
