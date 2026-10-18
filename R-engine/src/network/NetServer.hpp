/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetServer
*/

#ifndef NETSERVER_HPP_
#define NETSERVER_HPP_

#include <chrono>
#include <cstdint>
#include <deque>
#include <map>
#include <random>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>
#include "Connection.hpp"
#include "EngineMessages.hpp"
#include "MessageRegistry.hpp"
#include "ServerReplication.hpp"
#include "UdpSocket.hpp"

namespace rengine
{
    class Engine;

    // Authoritative server side of the network, owned by the Engine.
    //
    //     engine.getNetServer().listen(4242, 4);
    //     bus.subscribe<rengine::PeerConnected>(...);      // spawn the player's entity
    //     bus.subscribe<rengine::PeerDisconnected>(...);   // remove it, tell the others
    //     engine.getNetServer().broadcast(MyMessage{...});
    //
    // It validates every datagram (docs/protocol.md, section 8), runs the
    // handshake, one Connection per client, the abuse limits, the input
    // sync (ActionState of NetOwner entities) and the replication.
    class NetServer
    {
    public:
        using Clock = net::Connection::Clock;

        static constexpr int MAX_PACKETS_PER_SECOND = 300;
        static constexpr int MAX_MALFORMED = 30;
        static constexpr std::chrono::seconds MALFORMED_WINDOW{10};
        static constexpr std::size_t MAX_QUEUED_INPUTS = 64;
        // Inputs waiting beyond this are skipped so a late client catches up.
        static constexpr std::size_t MAX_INPUT_LAG = 3;
        static constexpr int FAREWELL_COPIES = 3;

        explicit NetServer(Engine &engine);
        ~NetServer();
        NetServer(NetServer const &) = delete;
        NetServer &operator=(NetServer const &) = delete;

        bool listen(std::uint16_t port, std::size_t maxPeers = 4);
        // Tells every client and closes the socket. No PeerDisconnected is published.
        void stop(DisconnectReason reason = DisconnectReason::ServerShutdown);
        bool isListening() const { return _listening; }

        template <class T>
        void send(PeerId peer, T const &message)
        {
            auto const &info = _messages.info<T>();
            sendRaw(peer, info.id, _messages.encode(message), info.reliability == Reliability::Reliable);
        }

        template <class T>
        void broadcast(T const &message, PeerId except = NO_PEER)
        {
            auto const &info = _messages.info<T>();
            broadcastRaw(info.id, _messages.encode(message), info.reliability == Reliability::Reliable, except);
        }

        void sendRaw(PeerId peer, std::uint8_t msgId, std::span<const std::uint8_t> payload, bool reliable);
        void broadcastRaw(std::uint8_t msgId, std::span<const std::uint8_t> payload, bool reliable, PeerId except = NO_PEER);

        // Disconnects the peer at the end of this step; PeerDisconnected follows.
        void kick(PeerId peer, DisconnectReason reason = DisconnectReason::Kicked);

        std::vector<PeerId> const &peers() const { return _peerIds; }
        bool hasPeer(PeerId peer) const { return _peers.contains(peer); }
        std::string peerName(PeerId peer) const;
        std::chrono::milliseconds rtt(PeerId peer) const;
        std::uint32_t lastInputSeq(PeerId peer) const;
        // Totals since listen(), all peers included.
        net::NetStats stats() const;
        std::size_t droppedDatagrams() const { return _socket.dropped(); }

        // Called by the Engine at the start and at the end of every tick.
        void beginTick();
        void endTick();

    private:
        struct Peer {
            Peer(PeerId id, net::NetAddress address, std::uint64_t nonce, std::string name, std::uint32_t token,
                Clock::time_point now) :
                id(id), address(address), nonce(nonce), name(std::move(name)), connection(token, now),
                floodWindowStart(now), malformedWindowStart(now)
            {}

            PeerId id;
            net::NetAddress address;
            std::uint64_t nonce;
            std::string name;
            net::Connection connection;
            bool closing = false;

            Clock::time_point floodWindowStart;
            int packetsInWindow = 0;
            Clock::time_point malformedWindowStart;
            int malformed = 0;

            std::deque<net::InputFrame> inputs;
            std::uint32_t lastQueuedInput = 0;
            std::uint32_t lastAppliedInput = 0;
            std::uint32_t actions = 0;
        };

        struct PendingClose {
            PeerId peer;
            DisconnectReason reason;
            bool notify;
        };

        Engine &_engine;
        MessageRegistry &_messages;
        net::UdpSocket _socket;
        ServerReplication _replication;
        bool _listening = false;
        std::size_t _maxPeers = 4;
        std::map<PeerId, Peer> _peers;
        std::vector<PeerId> _peerIds;
        std::unordered_map<net::NetAddress, PeerId> _byAddress;
        std::vector<PendingClose> _closing;
        PeerId _nextPeerId = 1;
        std::mt19937_64 _rng{std::random_device{}()};
        net::NetStats _closedStats;

        void handleDatagram(net::Datagram const &datagram, Clock::time_point now);
        void handleConnect(net::NetAddress const &from, Peer *existing, net::PacketHeader const &header,
            std::span<const std::uint8_t> payload, Clock::time_point now);
        void dispatch(Peer &peer, net::Connection::Message const &message);
        void pushInputs(Peer &peer, net::InputMessage const &input);
        void applyInputs();
        bool notePacket(Peer &peer, Clock::time_point now);
        void noteMalformed(Peer &peer, Clock::time_point now);
        void reject(net::NetAddress const &to, std::uint64_t nonce, DisconnectReason reason);
        void flush(Peer &peer);
        void processCloses();
        void closeNow(PeerId id, DisconnectReason reason, bool notify, bool publish);
        PeerId allocatePeerId();
    };
}

#endif /* !NETSERVER_HPP_ */
