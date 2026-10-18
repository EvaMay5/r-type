/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EngineMessages
*/

#ifndef ENGINEMESSAGES_HPP_
#define ENGINEMESSAGES_HPP_

#include <cstdint>
#include <string>
#include <vector>
#include "Protocol.hpp"

// Payloads of the engine messages handled by NetServer / NetClient themselves
// (ids 0..31). Spawn, Destroy and Snapshot are encoded by the replication.
namespace rengine::net
{
    struct ConnectRequest {
        std::uint32_t gameId = 0;
        std::uint64_t nonce = 0;
        std::string name;
        template <class Ar> bool serialize(Ar &ar) { return ar(gameId) && ar(nonce) && ar.string(name, MAX_NAME_LENGTH); }
    };

    struct ConnectAccept {
        std::uint64_t nonce = 0;
        PeerId peer = NO_PEER;
        std::uint8_t tickRate = 0;
        std::uint8_t snapshotRate = 0;
        template <class Ar> bool serialize(Ar &ar) { return ar(nonce) && ar(peer) && ar(tickRate) && ar(snapshotRate); }
    };

    struct ConnectReject {
        std::uint64_t nonce = 0;
        DisconnectReason reason = DisconnectReason::Quit;
        template <class Ar> bool serialize(Ar &ar) { return ar(nonce) && ar(reason); }
    };

    struct Disconnect {
        DisconnectReason reason = DisconnectReason::Quit;
        template <class Ar> bool serialize(Ar &ar) { return ar(reason); }
    };

    struct Ping {
        std::uint32_t id = 0;
        std::uint32_t timeMs = 0;
        template <class Ar> bool serialize(Ar &ar) { return ar(id) && ar(timeMs); }
    };

    struct InputFrame {
        std::uint32_t seq = 0;
        std::uint32_t actions = 0;
        template <class Ar> bool serialize(Ar &ar) { return ar(seq) && ar(actions); }
    };

    // Sent every tick, unreliable: the last INPUT_REDUNDANCY frames, newest
    // first, so one lost packet loses no input.
    inline constexpr std::size_t INPUT_REDUNDANCY = 8;
    struct InputMessage {
        std::vector<InputFrame> frames;
        template <class Ar> bool serialize(Ar &ar) { return ar.vector(frames, INPUT_REDUNDANCY) && !frames.empty(); }
    };
}

#endif /* !ENGINEMESSAGES_HPP_ */
