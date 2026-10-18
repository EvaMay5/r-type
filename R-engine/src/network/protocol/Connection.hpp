/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Connection
*/

#ifndef CONNECTION_HPP_
#define CONNECTION_HPP_

#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <vector>
#include "Header.hpp"

namespace rengine::net
{
    struct NetStats {
        std::uint64_t packetsSent = 0;
        std::uint64_t packetsReceived = 0;
        std::uint64_t bytesSent = 0;
        std::uint64_t bytesReceived = 0;
        std::uint64_t resent = 0;
    };

    // Reliability layer of one established session (docs/protocol.md, section 4):
    // seq / ack / ack_bits on every packet, reliable messages resent until
    // acknowledged and delivered once and in order, PING / PONG for the RTT,
    // standalone ACK, timeouts.
    //
    // It owns no socket and reads no clock: the caller passes `now`, feeds the
    // packets of this peer to receive(), and sends what takeOutgoing() returns.
    // This makes it testable on a simulated network (tests/ConnectionTests.cpp).
    class Connection
    {
    public:
        using Clock = std::chrono::steady_clock;
        using TimePoint = Clock::time_point;
        using Duration = Clock::duration;

        struct Message {
            std::uint8_t id = 0;
            std::vector<std::uint8_t> payload;
        };

        static constexpr std::size_t MAX_IN_FLIGHT = 64;
        static constexpr std::size_t MAX_PENDING = 1024;
        static constexpr std::uint16_t RECEIVE_WINDOW = 64;
        static constexpr std::size_t MAX_DELIVERED = 4096;
        static constexpr std::chrono::seconds TIMEOUT{5};
        static constexpr std::chrono::seconds RELIABLE_TIMEOUT{10};
        static constexpr std::chrono::milliseconds MIN_RESEND_DELAY{50};
        static constexpr std::chrono::milliseconds ACK_DELAY{33};
        static constexpr std::chrono::seconds PING_INTERVAL{1};
        static constexpr std::chrono::milliseconds INITIAL_RTT{100};

        Connection(std::uint32_t token, TimePoint now);

        // Feeds a packet whose header was validated and whose token matches.
        // Returns false when it is dropped (too far ahead): it is then not
        // recorded as received, so it is never acknowledged.
        bool receive(PacketHeader const &header, std::span<const std::uint8_t> payload, TimePoint now);

        // Next delivered message: unreliable ones in arrival order, reliable
        // ones strictly in send order and exactly once. Ping, Pong and Ack are
        // handled internally and never returned.
        std::optional<Message> poll();

        // Reliable messages go through the send window, others leave right
        // away. Returns false if the payload is too big or if the reliable
        // queue overflows (hasFailed() then becomes true).
        bool send(std::uint8_t id, std::span<const std::uint8_t> payload, bool reliable, TimePoint now);

        // Resends, PING and standalone ACK. Call once per tick.
        void update(TimePoint now);

        std::vector<std::vector<std::uint8_t>> takeOutgoing();

        // No packet from the peer for TIMEOUT.
        bool isTimedOut(TimePoint now) const { return now - _lastReceive > TIMEOUT; }
        // A reliable message was never acknowledged, or the queue overflowed.
        bool hasFailed() const { return _failed; }
        Duration rtt() const { return _rtt; }
        std::uint32_t token() const { return _token; }
        NetStats const &stats() const { return _stats; }
        std::size_t reliableInFlight() const { return _inFlight.size(); }
        std::size_t reliablePending() const { return _pending.size(); }

    private:
        static constexpr std::size_t SENT_HISTORY = 1024;

        struct SentRecord {
            std::uint16_t seq = 0;
            std::uint16_t relSeq = 0;
            bool valid = false;
            bool reliable = false;
        };

        struct ReliableMessage {
            std::uint16_t relSeq = 0;
            Message message;
            TimePoint firstSent{};
            TimePoint lastSent{};
        };

        std::uint32_t _token;
        TimePoint _epoch;
        bool _failed = false;
        NetStats _stats;

        // Sending
        std::uint16_t _nextSeq = 1;
        std::uint16_t _nextRelSend = 1;
        std::array<SentRecord, SENT_HISTORY> _sent{};
        std::deque<ReliableMessage> _pending;
        std::deque<ReliableMessage> _inFlight;
        std::vector<std::vector<std::uint8_t>> _outgoing;
        TimePoint _lastSend;

        // Receiving
        bool _hasReceived = false;
        std::uint16_t _remoteSeq = 0;
        std::uint32_t _receivedBits = 0;
        bool _ackPending = false;
        std::uint16_t _nextRelReceive = 1;
        std::array<std::optional<Message>, RECEIVE_WINDOW> _reorder;
        std::array<std::uint16_t, RECEIVE_WINDOW> _reorderSeq{};
        std::deque<Message> _delivered;
        TimePoint _lastReceive;

        // Keepalive
        std::uint32_t _nextPingId = 1;
        TimePoint _lastPing;
        Duration _rtt = INITIAL_RTT;
        bool _hasRttSample = false;

        bool isDuplicate(std::uint16_t seq) const;
        void recordReceived(std::uint16_t seq);
        void processAcks(std::uint16_t ack, std::uint32_t ackBits);
        void acknowledge(std::uint16_t seq);
        bool acceptReliable(std::uint16_t relSeq, Message &&message);
        void handleUnreliable(Message &&message, TimePoint now);
        void deliver(Message &&message);
        void pumpReliable(TimePoint now);
        void transmit(Message const &message, bool reliable, std::uint16_t relSeq, TimePoint now);
        std::uint32_t millis(TimePoint now) const;
    };
}

#endif /* !CONNECTION_HPP_ */
