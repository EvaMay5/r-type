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
    struct Text {
        std::string str;
        std::reference_wrapper<const sf::Font> font;
        int zIndex = 0;
        int size;
        bool visible = true;

        Text(std::string str, const sf::Font &font, int size) : str(str), font(font), size(size) {};
    };
}

#endif /* !TEXT_HPP_ */
