/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetState
*/

#ifndef NETSTATE_HPP_
#define NETSTATE_HPP_

#include <cstdint>

namespace rtype {
    // Type-specific byte replicated as EntityState::state (e.g. net::BossState).
    struct NetState
    {
        std::uint8_t value = 0;
    };
}

#endif /* !NETSTATE_HPP_ */
