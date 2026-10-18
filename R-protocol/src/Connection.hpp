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
#include <vector>
#include "Header.hpp"
#include "Messages.hpp"

namespace rtnp
{
    // Reliability layer of one established session (sections 4 and 5):
    // seq / ack / ack_bits, reliable send window with resends, in-order
    // delivery of reliable messages, PING / PONG, RTT and timeouts.
    //
    // It owns no socket and reads no clock: the caller passes `now`, feeds
    // validated packets to receive(), and sends what takeOutgoing() returns.
    class Connection
    {
    public:
        using Clock = std::chrono::steady_clock;
        using TimePoint = Clock::time_point;
        using Duration = Clock::duration;

        static constexpr std::size_t MAX_IN_FLIGHT = 64;
        static constexpr std::size_t MAX_PENDING = 256;
        static constexpr std::uint16_t RECEIVE_WINDOW = 64;
        static constexpr std::size_t MAX_DELIVERED = 1024;
        static constexpr std::chrono::seconds TIMEOUT{10};
        static constexpr std::chrono::milliseconds MIN_RESEND_DELAY{50};
        static constexpr std::chrono::milliseconds ACK_DELAY{33};
        static constexpr std::chrono::seconds PING_INTERVAL{1};
        static constexpr std::chrono::milliseconds INITIAL_RTT{100};

        Connection(std::uint32_t sessionToken, TimePoint now);

        // Feeds a packet that passed validation steps 1-8 (header, session,
        // payload). Returns false when it must be dropped: it is then not
        // recorded as received, so it is never acknowledged (section 4.4).
        // PING, PONG and ACK are handled here; everything else is queued for poll().
        bool receive(Header const &header, Message message, TimePoint now);

        // Next delivered message: unreliable ones in arrival order, reliable
        // ones strictly in rel_seq order and exactly once.
        std::optional<Message> poll();

        // Reliable opcodes go through the send window; others leave right away.
        // Returns false if the pending reliable queue overflows (the caller
        // must then disconnect the peer).
        bool send(Message const &message, TimePoint now);

        // Resends, standalone ACK and PING. Call once per tick.
        void update(TimePoint now);

        std::vector<std::vector<std::uint8_t>> takeOutgoing();

        bool isTimedOut(TimePoint now) const;
        bool hasOverflowed() const { return _overflowed; }
        Duration rtt() const { return _rtt; }
        std::uint32_t sessionToken() const { return _token; }
        std::size_t reliableInFlight() const { return _inFlight.size(); }
        std::size_t reliablePending() const { return _pending.size(); }

    private:
        static constexpr std::size_t SENT_HISTORY = 1024;

        struct SentRecord {
            std::uint16_t seq = 0;
            std::uint16_t relSeq = 0;
            bool valid = false;
            bool reliable = false;
            bool acked = false;
        };

        struct ReliableMessage {
            std::uint16_t relSeq = 0;
            Message message;
            TimePoint firstSent{};
            TimePoint lastSent{};
        };

        struct BufferedMessage {
            std::uint16_t relSeq;
            Message message;
        };

        std::uint32_t _token;
        TimePoint _epoch;

        // Sending
        std::uint16_t _nextSeq = 1;
        std::uint16_t _nextRelSend = 1;
        std::array<SentRecord, SENT_HISTORY> _sent{};
        std::deque<ReliableMessage> _pending;
        std::deque<ReliableMessage> _inFlight;
        std::vector<std::vector<std::uint8_t>> _outgoing;
        TimePoint _lastSend;
        bool _overflowed = false;

        // Receiving
        bool _hasReceived = false;
        std::uint16_t _remoteSeq = 0;
        std::uint32_t _receivedBits = 0;
        bool _ackPending = false;
        std::uint16_t _nextRelReceive = 1;
        std::array<std::optional<BufferedMessage>, RECEIVE_WINDOW> _reorder;
        std::array<std::optional<std::uint16_t>, 256> _lastUnreliableSeq;
        std::deque<Message> _delivered;
        TimePoint _lastReceive;

        // Keepalive
        std::uint32_t _nextPingId = 1;
        TimePoint _lastPing;
        Duration _rtt = INITIAL_RTT;

        bool acceptReliable(std::uint16_t relSeq, Message &&message);
        void handleUnreliable(Message &&message, TimePoint now);
        void deliver(Message &&message);
        void recordReceived(std::uint16_t seq);
        void processAcks(std::uint16_t ack, std::uint32_t ackBits);
        void acknowledge(std::uint16_t seq);
        void pumpReliable(TimePoint now);
        void transmit(Message const &message, std::uint16_t relSeq, TimePoint now);
        std::uint32_t millis(TimePoint now) const;
    };
}

#endif /* !CONNECTION_HPP_ */
