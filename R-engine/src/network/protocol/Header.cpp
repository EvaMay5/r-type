/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Header
*/

#include "Header.hpp"
#include "ByteReader.hpp"
#include "ByteWriter.hpp"

namespace
{
    template <class Ar, class H>
    bool fields(Ar &ar, H &h)
    {
        return ar(h.magic) && ar(h.version) && ar(h.msgId) && ar(h.flags) && ar(h.token)
            && ar(h.seq) && ar(h.ack) && ar(h.ackBits) && ar(h.relSeq);
    }
}

rengine::net::HeaderStatus rengine::net::readHeader(std::span<const std::uint8_t> datagram, PacketHeader &header)
{
    if (datagram.size() < HEADER_SIZE || datagram.size() > MAX_DATAGRAM_SIZE)
        return HeaderStatus::BadSize;
    ByteReader reader(datagram.first(HEADER_SIZE));
    fields(reader, header);
    if (header.magic != MAGIC)
        return HeaderStatus::BadMagic;
    if (header.version != VERSION)
        return HeaderStatus::BadVersion;
    if (header.flags & ~flags::MASK)
        return HeaderStatus::BadFlags;
    return HeaderStatus::Ok;
}

void rengine::net::writeHeader(std::vector<std::uint8_t> &out, PacketHeader const &header)
{
    ByteWriter writer(out);
    fields(writer, header);
}
