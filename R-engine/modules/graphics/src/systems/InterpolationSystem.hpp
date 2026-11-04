/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InterpolationSystem
*/

#ifndef INTERPOLATIONSYSTEM_HPP_
#define INTERPOLATIONSYSTEM_HPP_

#include <algorithm>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Interpolation.hpp"
#include "Transform.hpp"

namespace rengine {
    class InterpolationSystem : public ISystem
    {
    public:
        InterpolationSystem() = default;
        ~InterpolationSystem() = default;

        void operator()(Engine &e) override
        {
            auto &transforms = e.getRegistry().getComponents<Transform>();
            auto const &interpolations = e.getRegistry().getComponents<Interpolation>();

            for (std::size_t i = 0; i < transforms.size() && i < interpolations.size(); ++i) {
                auto &transform = transforms[i];
                auto const &interp = interpolations[i];
                if (!transform || !interp)
                    continue;
                float t =
                    interp->duration > 0.f
                        ? std::min(interp->clock.getElapsedTime().asSeconds() / interp->duration,
                                   1.f)
                        : 1.f;
                transform->position = interp->from + (interp->to - interp->from) * t;
            }
        }
    };
}

#endif /* !INTERPOLATIONSYSTEM_HPP_ */
