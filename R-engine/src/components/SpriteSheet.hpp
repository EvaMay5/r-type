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
        int cellWidth;
        int cellHeight;
        int cellsCount;
        int offsetX = 0;
        int offsetY = 0;

        SpriteSheet(int cellWidth, int cellHeight, int cellsCount) : cellWidth(cellWidth), cellHeight(cellHeight), cellsCount(cellsCount) {};
        SpriteSheet(int cellWidth, int cellHeight, int cellsCount, int offsetX, int offsetY) : cellWidth(cellWidth), cellHeight(cellHeight), cellsCount(cellsCount), offsetX(offsetX), offsetY(offsetY) {};
    };
}

#endif /* !SPRITE_SHEET_HPP_ */
