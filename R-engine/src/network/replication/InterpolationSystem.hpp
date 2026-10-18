/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InterpolationSystem
*/

#ifndef INTERPOLATIONSYSTEM_HPP_
#define INTERPOLATIONSYSTEM_HPP_

#include <chrono>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "NetComponents.hpp"
#include "Transform.hpp"

namespace rengine
{
    // Client, once per frame: shows replicated entities slightly in the past
    // (EngineConfig::interpolationDelay), between the two snapshots around
    // that moment. Movement stays smooth with 30 snapshots per second and
    // survives a lost snapshot, at the cost of that small delay.
    class InterpolationSystem : public ISystem
    {
    public:
        void operator()(Engine &e) override
        {
            if (!e.getNetClient().isConnected())
                return;
            auto &r = e.getRegistry();
            auto &interpolations = r.getComponents<Interpolation>();
            auto &transforms = r.getComponents<Transform>();
            auto const &config = e.getConfig();
            double const delayTicks = std::chrono::duration<double>(config.interpolationDelay).count() * config.tickRate;
            double const renderTick = e.getNetClient().serverTime() - delayTicks;

            for (std::size_t i = 0; i < interpolations.size() && i < transforms.size(); ++i) {
                if (!interpolations[i] || !transforms[i] || interpolations[i]->samples.empty())
                    continue;
                auto &samples = interpolations[i]->samples;
                // Keep one sample before the render time.
                while (samples.size() > 2 && samples[1].tick <= renderTick)
                    samples.pop_front();
                auto const &a = samples.front();
                if (samples.size() == 1 || renderTick <= a.tick) {
                    transforms[i]->position = a.position;
                    continue;
                }
                auto const &b = samples[1];
                double const t = std::min(1.0, (renderTick - a.tick) / (b.tick - a.tick));
                transforms[i]->position = a.position + (b.position - a.position) * static_cast<float>(t);
            }
        }
    };
}

#endif /* !INTERPOLATIONSYSTEM_HPP_ */
