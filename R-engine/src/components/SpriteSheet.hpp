/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SpriteSheet.hpp
*/

#ifndef SPRITE_SHEET_HPP_
#define SPRITE_SHEET_HPP_

#include <string>
#include <SFML/System/Vector2.hpp>

namespace rengine {
    struct SpriteSheet {
        int cellWidth = 0;
        int cellHeight = 0;
        int cellsCount = 0;
        int offsetx = 0;
        int offsety = 0;
    };
}

#endif /* !SPRITE_SHEET_HPP_ */
