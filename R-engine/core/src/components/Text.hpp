/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** Text
*/

#ifndef TEXT_HPP_
#define TEXT_HPP_

#include <SFML/Graphics.hpp>

namespace rengine {
    struct Text
    {
        sf::Text text;
        sf::Font font;

        Text(std::string str, std::string fontPath, int size)
        {
            font.loadFromFile(fontPath);
            text.setFont(font);
            text.setString(str);
            text.setCharacterSize(size);
        };
    };
}

#endif /* !TEXT_HPP_ */
