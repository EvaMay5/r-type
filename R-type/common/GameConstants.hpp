/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameConstants
*/

#ifndef GAMECONSTANTS_HPP_
#define GAMECONSTANTS_HPP_

// Sizes shared by the server (hitboxes) and the client (sprite scale), so
// what you see is what collides. World units are pixels of the 1920x1080
// playfield; sprites are drawn SPRITE_SCALE times their texture size.
namespace rtype
{
    inline constexpr float SPRITE_SCALE = 2.4f;

    inline constexpr int SHIP_FRAME_W = 33;
    inline constexpr int SHIP_FRAME_H = 17;
    inline constexpr float SHIP_W = SHIP_FRAME_W * SPRITE_SCALE;
    inline constexpr float SHIP_H = SHIP_FRAME_H * SPRITE_SCALE;

    inline constexpr int FLYER_FRAME_W = 33;
    inline constexpr int FLYER_FRAME_H = 36;
    inline constexpr float FLYER_W = FLYER_FRAME_W * SPRITE_SCALE;
    inline constexpr float FLYER_H = FLYER_FRAME_H * SPRITE_SCALE;

    inline constexpr float SHOT_W = 16 * SPRITE_SCALE;
    inline constexpr float SHOT_H = 4 * SPRITE_SCALE;
}

#endif /* !GAMECONSTANTS_HPP_ */
