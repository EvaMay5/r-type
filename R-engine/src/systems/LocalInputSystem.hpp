/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** LocalInputSystem
*/

#ifndef LOCALINPUTSYSTEM_HPP_
#define LOCALINPUTSYSTEM_HPP_

#include "ISystem.hpp"
#include "Engine.hpp"
#include "ActionState.hpp"
#include "LocalPlayer.hpp"

namespace rengine
{
    // Copies the keyboard actions (InputManager::getActions) into the
    // ActionState of every LocalPlayer entity.
    class LocalInputSystem : public ISystem
    {
    public:
        void operator()(Engine &e) override
        {
            auto const &locals = e.getRegistry().getComponents<LocalPlayer>();
            auto &actions = e.getRegistry().getComponents<ActionState>();
            std::uint32_t const bits = e.getInputManager().getActions();

            for (std::size_t i = 0; i < locals.size() && i < actions.size(); ++i)
                if (locals[i] && actions[i])
                    actions[i]->set(bits);
        }
    };
}

#endif /* !LOCALINPUTSYSTEM_HPP_ */
