/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EntityFactory
*/

#ifndef ENTITYFACTORY_HPP_
#define ENTITYFACTORY_HPP_

#include <array>
#include <memory>
#include <optional>
#include <SFML/Graphics/Texture.hpp>
#include "Engine.hpp"
#include "Animation.hpp"
#include "Messages.hpp"

namespace rtype
{
    // Builds the visual entity (sprite, animation, scale) for a snapshot
    // record, from its type and variant.
    class EntityFactory
    {
    public:
        static constexpr std::size_t SHIP_COLOURS = 5; // rows of player.gif

        explicit EntityFactory(rengine::Engine &engine);

        // nullopt for entity types this client does not know (ignored, never a crash).
        std::optional<rengine::entity_t> create(rtnp::EntityState const &state);
        void createBackground();

    private:
        rengine::Engine &_engine;
        std::array<std::shared_ptr<const rengine::AnimationSet>, SHIP_COLOURS> _shipAnimations;
        std::shared_ptr<const rengine::AnimationSet> _flyerAnimation;

        rengine::entity_t spawnBase(rtnp::EntityState const &state, const sf::Texture &texture, int zIndex);
    };
}

#endif /* !ENTITYFACTORY_HPP_ */
