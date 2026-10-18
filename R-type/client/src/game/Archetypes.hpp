/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Archetypes
*/

#ifndef ARCHETYPES_HPP_
#define ARCHETYPES_HPP_

#include "Engine.hpp"

namespace rtype
{
    // Tells the engine how to display each replicated entity: sprites,
    // animations, sounds. Gameplay components stay on the server.
    void registerArchetypes(rengine::Engine &engine);
}

#endif /* !ARCHETYPES_HPP_ */
