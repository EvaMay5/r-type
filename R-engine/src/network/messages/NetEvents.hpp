/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetEvents
*/

#ifndef NETEVENTS_HPP_
#define NETEVENTS_HPP_

#include <string>
#include "Protocol.hpp"

// Events published on the EventBus by NetServer and NetClient, always on the
// game thread, at the start of a tick.
namespace rengine
{
    // A game message of type T was received (registered with MessageRegistry::add).
    // `peer` is the sender on a server, NO_PEER on a client.
    template <class T>
    struct NetMessage {
        PeerId peer;
        T data;
    };

    // Server side.
    struct PeerConnected {
        PeerId peer;
        std::string name;
    };

    // Server side. `reason` is Timeout when the client crashed or lost its network.
    struct PeerDisconnected {
        PeerId peer;
        std::string name;
        DisconnectReason reason;
    };

    // Client side: the handshake succeeded, `self` is our id on the server.
    struct ConnectedToServer {
        PeerId self;
    };

    // Client side: the connection failed or ended.
    struct DisconnectedFromServer {
        DisconnectReason reason;
    };
}

#endif /* !NETEVENTS_HPP_ */
