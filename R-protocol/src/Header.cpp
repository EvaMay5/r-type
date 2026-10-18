/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Header
*/

#include "Header.hpp"
#include "Codec.hpp"

rtnp::HeaderStatus rtnp::parseHeader(std::span<const std::uint8_t> datagram, Header &h)
{
    if (datagram.size() < HEADER_SIZE)
        return HeaderStatus::BadSize;

    Reader r(datagram.first(HEADER_SIZE));
    r.u16(h.magic);
    r.u8(h.version);
    r.u8(h.opcode);
    r.u16(h.payloadSize);
    r.u8(h.flags);
    r.u8(h.reserved);
    r.u32(h.sessionToken);
    r.u16(h.seq);
    r.u16(h.ack);
    r.u32(h.ackBits);
    r.u16(h.relSeq);

    if (datagram.size() > MAX_DATAGRAM_SIZE)
        return HeaderStatus::BadSize;
    if (h.magic != MAGIC)
        return HeaderStatus::BadMagic;
    if (h.version != VERSION)
        return HeaderStatus::VersionMismatch;
    if ((h.flags & ~FLAG_RELIABLE) != 0 || h.reserved != 0)
        return HeaderStatus::BadFlags;
    if (h.payloadSize != datagram.size() - HEADER_SIZE)
        return HeaderStatus::BadLength;
    return HeaderStatus::Ok;
}

void rtnp::writeHeader(std::vector<std::uint8_t> &out, Header const &h)
{
    Writer w(out);

    w.u16(h.magic);
    w.u8(h.version);
    w.u8(h.opcode);
    w.u16(h.payloadSize);
    w.u8(h.flags);
    w.u8(h.reserved);
    w.u32(h.sessionToken);
    w.u16(h.seq);
    w.u16(h.ack);
    w.u32(h.ackBits);
    w.u16(h.relSeq);
}
