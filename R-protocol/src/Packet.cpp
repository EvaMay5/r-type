/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Packet
*/

#include "Packet.hpp"

rtnp::PacketError rtnp::readPacket(std::span<const std::uint8_t> datagram, Direction sender, RawPacket &out)
{
    switch (parseHeader(datagram, out.header)) {
        case HeaderStatus::Ok: break;
        case HeaderStatus::BadSize: return PacketError::BadSize;
        case HeaderStatus::VersionMismatch: return PacketError::VersionMismatch;
        default: return PacketError::BadHeader;
    }
    out.info = findOpcode(out.header.opcode);
    if (!out.info)
        return PacketError::UnknownOpcode;
    if (!out.info->sentBy(sender))
        return PacketError::WrongDirection;
    if (out.header.isReliable() != out.info->reliable)
        return PacketError::BadReliableFlag;
    out.payload = datagram.subspan(HEADER_SIZE);
    return PacketError::None;
}

std::vector<std::uint8_t> rtnp::encodePacket(Header header, Message const &message)
{
    std::vector<std::uint8_t> payload;
    std::vector<std::uint8_t> out;
    Opcode const opcode = opcodeOf(message);

    encode(message, payload);
    header.opcode = static_cast<std::uint8_t>(opcode);
    header.payloadSize = static_cast<std::uint16_t>(payload.size());
    header.flags = opcodeInfo(opcode).reliable ? FLAG_RELIABLE : 0;
    if (!header.isReliable())
        header.relSeq = 0;
    out.reserve(HEADER_SIZE + payload.size());
    writeHeader(out, header);
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
}

std::vector<std::uint8_t> rtnp::encodeStandalone(Message const &message, std::uint32_t token, std::uint8_t version)
{
    Header header;

    header.version = version;
    header.sessionToken = token;
    return encodePacket(header, message);
}
