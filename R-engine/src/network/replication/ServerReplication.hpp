/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerReplication
*/

#ifndef SERVERREPLICATION_HPP_
#define SERVERREPLICATION_HPP_

#include <cstdint>
#include <vector>
#include "Protocol.hpp"

namespace rengine
{
    class Engine;
    class NetServer;

    // Keeps every client's copy of the Replicated entities up to date:
    // - a new Replicated entity gets a NetworkId and a reliable Spawn,
    // - a destroyed one a reliable Destroy,
    // - every 1 / snapshotRate s, an unreliable Snapshot with the replicated
    //   components of all of them, split in parts that fit one datagram.
    // A client that connects late first receives a Spawn for every entity.
    class ServerReplication
    {
    public:
        ServerReplication(Engine &engine, NetServer &server);

        void onPeerConnected(PeerId peer);
        // At the end of every tick, after destroyed entities were flushed.
        void update();

    private:
        Engine &_engine;
        NetServer &_server;
        std::uint32_t _nextNetId = 1;
        std::vector<std::uint32_t> _destroyed;

        std::vector<std::uint8_t> spawnEntry(std::size_t index) const;
        std::vector<std::uint8_t> snapshotEntry(std::size_t index) const;
        // Packs entries into as few payloads as possible, each starting with
        // `prefixSize` free bytes for the caller, then a u16 entry count.
        static std::vector<std::vector<std::uint8_t>> pack(std::vector<std::vector<std::uint8_t>> const &entries,
            std::size_t prefixSize);
        void sendBatches(std::uint8_t msgId, std::vector<std::vector<std::uint8_t>> const &entries, PeerId to);
    };
}

#endif /* !SERVERREPLICATION_HPP_ */
