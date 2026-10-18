/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Spawner
*/

#ifndef SPAWNER_HPP_
#define SPAWNER_HPP_

#include <cstdint>
#include "Engine.hpp"

// Server-side entity builders. Every entity gets Replicated{archetype}: the
// engine sends it to the clients, which add the sprites themselves.
namespace rtype::spawn
{
    rengine::entity_t ship(rengine::Engine &engine, rengine::PeerId owner, std::uint8_t slot);
    rengine::entity_t playerMissile(rengine::Engine &engine, sf::Vector2f position);
    rengine::entity_t enemy(rengine::Engine &engine, sf::Vector2f position, float speed);
    rengine::entity_t enemyMissile(rengine::Engine &engine, sf::Vector2f position);
}

#endif /* !SPAWNER_HPP_ */
