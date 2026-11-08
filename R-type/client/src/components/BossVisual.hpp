/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BossVisual
*/

#ifndef BOSSVISUAL_HPP_
#define BOSSVISUAL_HPP_

#include <cstdint>

namespace rtype {
    // Last net::BossState received for a boss, read by BossAnimationSystem.
    struct BossVisual
    {
        std::uint8_t state = 0;
    };
}

#endif /* !BOSSVISUAL_HPP_ */
