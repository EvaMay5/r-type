/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Protocol
*/

#include "Protocol.hpp"

const char *rengine::toString(DisconnectReason reason)
{
    switch (reason) {
        case DisconnectReason::Quit: return "quit";
        case DisconnectReason::Timeout: return "timed out";
        case DisconnectReason::ServerFull: return "server full";
        case DisconnectReason::WrongGame: return "wrong game";
        case DisconnectReason::VersionMismatch: return "version mismatch";
        case DisconnectReason::InvalidName: return "invalid name";
        case DisconnectReason::Kicked: return "kicked";
        case DisconnectReason::Malformed: return "too many malformed packets";
        case DisconnectReason::Flood: return "flooding";
        case DisconnectReason::ServerShutdown: return "server shutdown";
        case DisconnectReason::ConnectFailed: return "cannot reach the server";
        case DisconnectReason::Overflow: return "too many pending messages";
    }
    return "unknown reason";
}
