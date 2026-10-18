/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Connection
*/

#include <algorithm>
#include <utility>
#include "Connection.hpp"
#include "ByteReader.hpp"
#include "ByteWriter.hpp"
#include "EngineMessages.hpp"
#include "SeqMath.hpp"

using rengine::net::Connection;

Connection::Connection(std::uint32_t token, TimePoint now) :
    _token(token), _epoch(now), _lastSend(now), _lastReceive(now), _lastPing(now)
{}

bool Connection::receive(PacketHeader const &header, std::span<const std::uint8_t> payload, TimePoint now)
{
    if (isDuplicate(header.seq))
        return true;
    Message message{header.msgId, std::vector<std::uint8_t>(payload.begin(), payload.end())};
    if (header.isReliable()) {
        if (!acceptReliable(header.relSeq, std::move(message)))
            return false;
    } else {
        // Unreliable and older than everything tracked: stale, drop it.
        if (_hasReceived && seqDistance(_remoteSeq, header.seq) > 32)
            return false;
        handleUnreliable(std::move(message), now);
    }
    if (header.hasAck())
        processAcks(header.ack, header.ackBits);
    recordReceived(header.seq);
    // A lone ACK needs no ACK back, otherwise the two peers would ping-pong.
    if (header.msgId != msg::Ack)
        _ackPending = true;
    _lastReceive = now;
    ++_stats.packetsReceived;
    _stats.bytesReceived += HEADER_SIZE + payload.size();
    return true;
}

std::optional<Connection::Message> Connection::poll()
{
    if (_delivered.empty())
        return std::nullopt;
    Message message = std::move(_delivered.front());
    _delivered.pop_front();
    return message;
}

bool Connection::send(std::uint8_t id, std::span<const std::uint8_t> payload, bool reliable, TimePoint now)
{
    if (payload.size() > MAX_PAYLOAD_SIZE)
        return false;
    Message message{id, std::vector<std::uint8_t>(payload.begin(), payload.end())};
    if (!reliable) {
        transmit(message, false, 0, now);
        return true;
    }
    if (_pending.size() >= MAX_PENDING) {
        _failed = true;
        return false;
    }
    _pending.push_back(ReliableMessage{_nextRelSend++, std::move(message), {}, {}});
    pumpReliable(now);
    return true;
}

void Connection::update(TimePoint now)
{
    Duration const resendDelay = std::max<Duration>(MIN_RESEND_DELAY, _rtt * 3 / 2);

    for (auto &reliable : _inFlight) {
        if (now - reliable.firstSent > RELIABLE_TIMEOUT)
            _failed = true;
        if (now - reliable.lastSent >= resendDelay) {
            transmit(reliable.message, true, reliable.relSeq, now);
            reliable.lastSent = now;
            ++_stats.resent;
        }
    }
    pumpReliable(now);
    if (now - _lastPing >= PING_INTERVAL) {
        _lastPing = now;
        transmit(Message{msg::Ping, toBytes(Ping{_nextPingId++, millis(now)})}, false, 0, now);
    }
    if (_ackPending && now - _lastSend >= ACK_DELAY)
        transmit(Message{msg::Ack, {}}, false, 0, now);
}

std::vector<std::vector<std::uint8_t>> Connection::takeOutgoing()
{
    return std::exchange(_outgoing, {});
}

bool Connection::isDuplicate(std::uint16_t seq) const
{
    if (!_hasReceived)
        return false;
    if (seq == _remoteSeq)
        return true;
    std::uint16_t const behind = seqDistance(_remoteSeq, seq);
    return behind >= 1 && behind <= 32 && (_receivedBits & (1u << (behind - 1)));
}

void Connection::recordReceived(std::uint16_t seq)
{
    if (!_hasReceived) {
        _hasReceived = true;
        _remoteSeq = seq;
        _receivedBits = 0;
        return;
    }
    if (seqNewer(seq, _remoteSeq)) {
        std::uint16_t const shift = static_cast<std::uint16_t>(seq - _remoteSeq);
        if (shift > 32)
            _receivedBits = 0;
        else if (shift == 32)
            _receivedBits = 1u << 31;
        else
            _receivedBits = (_receivedBits << shift) | (1u << (shift - 1));
        _remoteSeq = seq;
        return;
    }
    std::uint16_t const behind = seqDistance(_remoteSeq, seq);
    if (behind >= 1 && behind <= 32)
        _receivedBits |= 1u << (behind - 1);
}

void Connection::processAcks(std::uint16_t ack, std::uint32_t ackBits)
{
    acknowledge(ack);
    for (std::uint16_t i = 0; i < 32; ++i)
        if (ackBits & (1u << i))
            acknowledge(static_cast<std::uint16_t>(ack - 1 - i));
}

void Connection::acknowledge(std::uint16_t seq)
{
    SentRecord &record = _sent[seq % SENT_HISTORY];
    if (!record.valid || record.seq != seq)
        return;
    record.valid = false;
    if (!record.reliable)
        return;
    std::erase_if(_inFlight, [&](ReliableMessage const &m) { return m.relSeq == record.relSeq; });
}

bool Connection::acceptReliable(std::uint16_t relSeq, Message &&message)
{
    // Already delivered: a resend whose ACK was lost. Ack it again, deliver nothing.
    if (seqNewer(_nextRelReceive, relSeq))
        return true;
    std::uint16_t const ahead = static_cast<std::uint16_t>(relSeq - _nextRelReceive);
    if (ahead >= RECEIVE_WINDOW)
        return false;
    if (ahead > 0) {
        std::size_t const slot = relSeq % RECEIVE_WINDOW;
        if (!_reorder[slot]) {
            _reorder[slot] = std::move(message);
            _reorderSeq[slot] = relSeq;
        }
        return true;
    }
    deliver(std::move(message));
    ++_nextRelReceive;
    for (std::size_t slot = _nextRelReceive % RECEIVE_WINDOW;
        _reorder[slot] && _reorderSeq[slot] == _nextRelReceive;
        slot = _nextRelReceive % RECEIVE_WINDOW) {
        deliver(std::move(*_reorder[slot]));
        _reorder[slot].reset();
        ++_nextRelReceive;
    }
    return true;
}

void Connection::handleUnreliable(Message &&message, TimePoint now)
{
    if (message.id == msg::Ack)
        return;
    if (message.id == msg::Ping) {
        Ping ping;
        if (fromBytes(message.payload, ping))
            transmit(Message{msg::Pong, toBytes(ping)}, false, 0, now);
        return;
    }
    if (message.id == msg::Pong) {
        Ping pong;
        if (!fromBytes(message.payload, pong))
            return;
        std::uint32_t const sentAt = pong.timeMs;
        std::uint32_t const nowMs = millis(now);
        if (nowMs >= sentAt && nowMs - sentAt < 10000) {
            Duration const sample = std::chrono::milliseconds(nowMs - sentAt);
            // The first sample replaces the initial guess; then smoothed as in TCP.
            _rtt = _hasRttSample ? (_rtt * 7 + sample) / 8 : sample;
            _hasRttSample = true;
        }
        return;
    }
    deliver(std::move(message));
}

void Connection::deliver(Message &&message)
{
    if (_delivered.size() >= MAX_DELIVERED) {
        // The owner stopped polling: better to fail than to grow forever.
        _failed = true;
        return;
    }
    _delivered.push_back(std::move(message));
}

void Connection::pumpReliable(TimePoint now)
{
    while (_inFlight.size() < MAX_IN_FLIGHT && !_pending.empty()) {
        ReliableMessage reliable = std::move(_pending.front());
        _pending.pop_front();
        reliable.firstSent = now;
        reliable.lastSent = now;
        transmit(reliable.message, true, reliable.relSeq, now);
        _inFlight.push_back(std::move(reliable));
    }
}

void Connection::transmit(Message const &message, bool reliable, std::uint16_t relSeq, TimePoint now)
{
    PacketHeader header;
    header.msgId = message.id;
    header.flags = static_cast<std::uint8_t>((reliable ? flags::RELIABLE : 0) | (_hasReceived ? flags::ACK_VALID : 0));
    header.token = _token;
    header.seq = _nextSeq++;
    header.ack = _remoteSeq;
    header.ackBits = _receivedBits;
    header.relSeq = reliable ? relSeq : 0;
    _sent[header.seq % SENT_HISTORY] = SentRecord{header.seq, header.relSeq, true, reliable};

    std::vector<std::uint8_t> datagram;
    datagram.reserve(HEADER_SIZE + message.payload.size());
    writeHeader(datagram, header);
    datagram.insert(datagram.end(), message.payload.begin(), message.payload.end());
    ++_stats.packetsSent;
    _stats.bytesSent += datagram.size();
    _outgoing.push_back(std::move(datagram));
    _lastSend = now;
    _ackPending = false;
}

std::uint32_t Connection::millis(TimePoint now) const
{
    return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - _epoch).count());
}
