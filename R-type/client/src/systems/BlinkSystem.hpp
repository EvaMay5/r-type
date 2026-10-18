/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BlinkSystem
*/

#ifndef BLINKSYSTEM_HPP_
#define BLINKSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "Sprite.hpp"
#include "NetEntity.hpp"

namespace rtype
{
    // Invulnerable entities (after a respawn) blink.
    class BlinkSystem : public rengine::ISystem
    {
    public:
        static constexpr std::uint64_t HALF_PERIOD = 4; // ticks

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &entities = r.getComponents<NetEntity>();
            auto &sprites = r.getComponents<rengine::Sprite>();
            bool const phase = (e.getTick() / HALF_PERIOD) % 2 == 0;

            for (std::size_t i = 0; i < entities.size() && i < sprites.size(); ++i)
            {
                if (entities[i] && sprites[i])
                    sprites[i]->visible = !(entities[i]->flags & rtnp::EntityFlags::INVULNERABLE) || phase;
            }
        }
    };
}

#endif /* !BLINKSYSTEM_HPP_ */
