/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Connection
*/

#include <algorithm>
#include <utility>
#include "Connection.hpp"
#include "OpcodeTable.hpp"
#include "Packet.hpp"
#include "SeqMath.hpp"

rtnp::Connection::Connection(std::uint32_t sessionToken, TimePoint now) :
    _token(sessionToken),
    _epoch(now),
    _lastSend(now),
    _lastReceive(now),
    _lastPing(now)
{}

bool rtnp::Connection::receive(Header const &header, Message message, TimePoint now)
{
    if (header.isReliable()) {
        if (!acceptReliable(header.relSeq, std::move(message)))
            return false;
    } else {
        Opcode const opcode = opcodeOf(message);
        auto &last = _lastUnreliableSeq[static_cast<std::uint8_t>(opcode)];
        // Older than the newest packet of the same opcode: stale. Snapshot
        // parts are exempt, the receiver orders them by server_tick (7.3).
        if (opcode != Opcode::WorldSnapshot && last && !seqNewer(header.seq, *last))
            return false;
        last = header.seq;
        handleUnreliable(std::move(message), now);
    }
    recordReceived(header.seq);
    processAcks(header.ack, header.ackBits);
    _lastReceive = now;
    return true;
}

std::optional<rtnp::Message> rtnp::Connection::poll()
{
    if (_delivered.empty())
        return std::nullopt;
    Message message = std::move(_delivered.front());
    _delivered.pop_front();
    return message;
}

bool rtnp::Connection::send(Message const &message, TimePoint now)
{
    if (!opcodeInfo(opcodeOf(message)).reliable) {
        transmit(message, 0, now);
        return true;
    }
    if (_pending.size() >= MAX_PENDING) {
        _overflowed = true;
        return false;
    }
    _pending.push_back(ReliableMessage{.relSeq = _nextRelSend++, .message = message});
    pumpReliable(now);
    return true;
}

void rtnp::Connection::update(TimePoint now)
{
    pumpReliable(now);

    Duration const resendDelay = std::max<Duration>(MIN_RESEND_DELAY, _rtt * 3 / 2);
    for (auto &reliable : _inFlight) {
        if (now - reliable.lastSent >= resendDelay) {
            // New seq, same rel_seq (section 4.2).
            transmit(reliable.message, reliable.relSeq, now);
            reliable.lastSent = now;
        }
    }
    if (now - _lastPing >= PING_INTERVAL) {
        transmit(Ping{.pingId = _nextPingId++, .sendTimeMs = millis(now)}, 0, now);
        _lastPing = now;
    }
    if (_ackPending && now - _lastSend >= ACK_DELAY)
        transmit(Ack{}, 0, now);
}

std::vector<std::vector<std::uint8_t>> rtnp::Connection::takeOutgoing()
{
    return std::exchange(_outgoing, {});
}

bool rtnp::Connection::isTimedOut(TimePoint now) const
{
    if (now - _lastReceive >= TIMEOUT)
        return true;
    // The front of the window is the oldest unacknowledged reliable message.
    return !_inFlight.empty() && now - _inFlight.front().firstSent >= TIMEOUT;
}

bool rtnp::Connection::acceptReliable(std::uint16_t relSeq, Message &&message)
{
    if (seqNewer(_nextRelReceive, relSeq))
        return true; // already delivered: acknowledge again, don't process again
    if (seqDistance(_nextRelReceive, relSeq) > RECEIVE_WINDOW)
        return false; // too far ahead: dropped and not acknowledged

    auto &slot = _reorder[relSeq % RECEIVE_WINDOW];
    if (!slot)
        slot = BufferedMessage{relSeq, std::move(message)};
    while (true) {
        auto &next = _reorder[_nextRelReceive % RECEIVE_WINDOW];
        if (!next || next->relSeq != _nextRelReceive)
            break;
        deliver(std::move(next->message));
        next.reset();
        ++_nextRelReceive;
    }
    return true;
}

void rtnp::Connection::handleUnreliable(Message &&message, TimePoint now)
{
    if (auto const *ping = std::get_if<Ping>(&message)) {
        transmit(Pong{.pingId = ping->pingId, .sendTimeMs = ping->sendTimeMs}, 0, now);
        return;
    }
    if (auto const *pong = std::get_if<Pong>(&message)) {
        std::uint32_t const sample = millis(now) - pong->sendTimeMs;
        if (sample <= std::chrono::milliseconds(TIMEOUT).count())
            _rtt = _rtt * 7 / 8 + std::chrono::milliseconds(sample) / 8;
        return;
    }
    if (std::holds_alternative<Ack>(message))
        return;
    deliver(std::move(message));
}

void rtnp::Connection::deliver(Message &&message)
{
    if (_delivered.size() < MAX_DELIVERED)
        _delivered.push_back(std::move(message));
}

void rtnp::Connection::recordReceived(std::uint16_t seq)
{
    _ackPending = true;
    if (!_hasReceived) {
        _hasReceived = true;
        _remoteSeq = seq;
        _receivedBits = 0;
        return;
    }
    if (seqNewer(seq, _remoteSeq)) {
        std::uint16_t const shift = seqDistance(_remoteSeq, seq);
        // Bit i = packet (ack - 1 - i): the old _remoteSeq becomes bit shift-1.
        std::uint64_t bits = shift > 32 ? 0 : (std::uint64_t(_receivedBits) << shift);
        if (shift <= 32)
            bits |= std::uint64_t(1) << (shift - 1);
        _receivedBits = static_cast<std::uint32_t>(bits);
        _remoteSeq = seq;
        return;
    }
    std::uint16_t const back = seqDistance(seq, _remoteSeq);
    if (back >= 1 && back <= 32)
        _receivedBits |= 1u << (back - 1);
}

void rtnp::Connection::processAcks(std::uint16_t ack, std::uint32_t ackBits)
{
    acknowledge(ack);
    for (std::uint16_t i = 0; i < 32; ++i) {
        if (ackBits & (1u << i))
            acknowledge(static_cast<std::uint16_t>(ack - 1 - i));
    }
}

void rtnp::Connection::acknowledge(std::uint16_t seq)
{
    auto &record = _sent[seq % SENT_HISTORY];

    if (!record.valid || record.seq != seq || record.acked)
        return;
    record.acked = true;
    if (!record.reliable)
        return;
    auto it = std::find_if(_inFlight.begin(), _inFlight.end(),
        [&record](ReliableMessage const &m) { return m.relSeq == record.relSeq; });
    if (it != _inFlight.end())
        _inFlight.erase(it);
}

void rtnp::Connection::pumpReliable(TimePoint now)
{
    while (_inFlight.size() < MAX_IN_FLIGHT && !_pending.empty()) {
        ReliableMessage reliable = std::move(_pending.front());
        _pending.pop_front();
        transmit(reliable.message, reliable.relSeq, now);
        reliable.firstSent = now;
        reliable.lastSent = now;
        _inFlight.push_back(std::move(reliable));
    }
}

void rtnp::Connection::transmit(Message const &message, std::uint16_t relSeq, TimePoint now)
{
    Header header;
    bool const reliable = opcodeInfo(opcodeOf(message)).reliable;

    header.sessionToken = _token;
    header.seq = _nextSeq++;
    header.ack = _remoteSeq;
    header.ackBits = _receivedBits;
    header.relSeq = reliable ? relSeq : 0;
    _outgoing.push_back(encodePacket(header, message));
    _sent[header.seq % SENT_HISTORY] = SentRecord{
        .seq = header.seq, .relSeq = header.relSeq, .valid = true, .reliable = reliable, .acked = false};
    _lastSend = now;
    _ackPending = false; // every packet carries the acks
}

std::uint32_t rtnp::Connection::millis(TimePoint now) const
{
    return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - _epoch).count());
}
