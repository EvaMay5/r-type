/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ExtrapolationSystem
*/

#ifndef EXTRAPOLATIONSYSTEM_HPP_
#define EXTRAPOLATIONSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Velocity.hpp"
#include "NetEntity.hpp"

namespace rtype
{
    // Between snapshots the engine's PositionSystem keeps moving entities with
    // their last velocity. An entity missing from updates for more than
    // 250 ms is frozen (section 7.3).
    class ExtrapolationSystem : public rengine::ISystem
    {
    public:
        static constexpr std::uint64_t MAX_TICKS = 15; // 250 ms at 60 Hz

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &entities = r.getComponents<NetEntity>();
            auto &velocities = r.getComponents<rengine::Velocity>();

            for (std::size_t i = 0; i < entities.size() && i < velocities.size(); ++i)
            {
                if (entities[i] && velocities[i] && e.getTick() - entities[i]->lastUpdateTick > MAX_TICKS)
                    *velocities[i] = rengine::Velocity();
            }
        }
    };
}

#endif /* !EXTRAPOLATIONSYSTEM_HPP_ */
