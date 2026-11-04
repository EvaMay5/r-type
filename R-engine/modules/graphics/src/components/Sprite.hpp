/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Sprite
*/

#ifndef SPRITE_HPP_
#define SPRITE_HPP_

#include <functional>
#include <optional>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace rengine {
    struct Sprite
    {
        std::reference_wrapper<const sf::Texture> texture;
        std::optional<sf::IntRect> textureRect = std::nullopt;
        int zIndex = 0;
        bool visible = true;

        Sprite(const sf::Texture &texture) :
            texture(texture)
        {}
        Sprite(const sf::Texture &texture, int zIndex) :
            texture(texture),
            zIndex(zIndex)
        {}
        Sprite(const sf::Texture &texture, int offsetX, int offsetY, int sizeX, int sizeY) :
            texture(texture),
            textureRect(sf::IntRect({offsetX, offsetY}, {sizeX, sizeY}))
        {}
        Sprite(const sf::Texture &texture, int offsetX, int offsetY, int sizeX, int sizeY,
               int zIndex) :
            texture(texture),
            textureRect(sf::IntRect({offsetX, offsetY}, {sizeX, sizeY})),
            zIndex(zIndex)
        {}
        template <typename... Args>
        Sprite(sf::Texture &&, Args &&...) = delete;
    };
}

#endif /* !SPRITE_HPP_ */
