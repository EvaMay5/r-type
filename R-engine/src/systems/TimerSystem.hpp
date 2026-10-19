/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** TimerSystem
*/

#ifndef TIMERSYSTEM_HPP_
    #define TIMERSYSTEM_HPP_

    #include "ISystem.hpp"
    #include "Invincible.hpp"
    #include "Engine.hpp"

namespace rengine
{
    class TimerSystem : public ISystem
    {
    public:
        TimerSystem() = default;
        ~TimerSystem() = default;

        void operator()(Engine &e) override
        {
            const auto &invincibles = e.getRegistry().getComponents<Invincible>();

            for (std::size_t i = 0; i < invincibles.size(); ++i) {
                auto &invincible = invincibles[i];

                if (invincible && invincible->time != invincible->ALWAYS && invincible->clock.getElapsedTime().asMilliseconds() >= invincible->time)
                    e.getRegistry().removeComponent<Invincible>(e.getRegistry().entityFromIndex(i));
            }

        }
    };
}
#endif /* !TIMERSYSTEM_HPP_ */
