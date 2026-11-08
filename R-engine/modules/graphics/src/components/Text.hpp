/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** Text
*/

#ifndef TEXT_HPP_
#define TEXT_HPP_

#include <string>
#include <utility>
#include <SFML/Graphics/Color.hpp>
#include "ResourceId.hpp"

namespace rengine {
    struct Text
    {
        std::string str;
        FontId font;
        int zIndex = 0;
        int size;
        bool visible = true;
        bool centered = false;
        sf::Color color = sf::Color::White;

        Text(std::string str, FontId font, int size) :
            str(std::move(str)),
            font(font),
            size(size)
        {}
    };
}

#endif /* !TEXT_HPP_ */
