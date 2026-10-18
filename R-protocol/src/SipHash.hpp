/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SipHash
*/

#ifndef SIPHASH_HPP_
#define SIPHASH_HPP_

#include <array>
#include <cstdint>
#include <span>

namespace rtnp
{
    using SipKey = std::array<std::uint8_t, 16>;

    // SipHash-2-4 (Aumasson & Bernstein), used for the handshake cookie (section 5).
    std::uint64_t sipHash24(SipKey const &key, std::span<const std::uint8_t> data);
}

#endif /* !SIPHASH_HPP_ */
