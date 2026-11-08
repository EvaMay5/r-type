/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Sprite
*/

#ifndef SPRITE_HPP_
#define SPRITE_HPP_

#include <optional>
#include <SFML/Graphics/Rect.hpp>
#include "ResourceId.hpp"

namespace rengine {
    struct Sprite
    {
        TextureId texture;
        std::optional<sf::IntRect> textureRect = std::nullopt;
        int zIndex = 0;
        bool visible = true;

        Sprite(TextureId texture) :
            texture(texture)
        {}
        Sprite(TextureId texture, int zIndex) :
            texture(texture),
            zIndex(zIndex)
        {}
        Sprite(TextureId texture, int offsetX, int offsetY, int sizeX, int sizeY) :
            texture(texture),
            textureRect(sf::IntRect({offsetX, offsetY}, {sizeX, sizeY}))
        {}
        Sprite(TextureId texture, int offsetX, int offsetY, int sizeX, int sizeY, int zIndex) :
            texture(texture),
            textureRect(sf::IntRect({offsetX, offsetY}, {sizeX, sizeY})),
            zIndex(zIndex)
        {}
    };
}

#endif /* !SPRITE_HPP_ */
