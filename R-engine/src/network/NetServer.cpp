/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetServer
*/

#include <algorithm>
#include <utility>
#include <iostream>
#include "NetServer.hpp"
#include "Engine.hpp"
#include "ActionState.hpp"
#include "NetComponents.hpp"

rengine::NetServer::NetServer(Engine &engine) :
    _engine(engine), _messages(engine.getMessages()), _replication(engine, *this)
{}

rengine::NetServer::~NetServer()
{
    stop();
}

bool rengine::NetServer::listen(std::uint16_t port, std::size_t maxPeers)
{
    stop();
    if (!_socket.open(port))
        return false;
    _maxPeers = maxPeers;
    _listening = true;
    std::cout << "[Network] server listening on UDP port " << port << std::endl;
    return true;
}

void rengine::NetServer::stop(DisconnectReason reason)
{
    if (!_listening)
        return;
    for (PeerId id : std::vector<PeerId>(_peerIds))
        closeNow(id, reason, true, false);
    _closing.clear();
    _socket.close();
    _listening = false;
}

void rengine::NetServer::sendRaw(PeerId peer, std::uint8_t msgId, std::span<const std::uint8_t> payload, bool reliable)
{
    auto it = _peers.find(peer);
    if (it == _peers.end() || it->second.closing)
        return;
    if (!it->second.connection.send(msgId, payload, reliable, Clock::now()) && it->second.connection.hasFailed())
        kick(peer, DisconnectReason::Overflow);
}

void rengine::NetServer::broadcastRaw(std::uint8_t msgId, std::span<const std::uint8_t> payload, bool reliable, PeerId except)
{
    for (PeerId peer : _peerIds)
        if (peer != except)
            sendRaw(peer, msgId, payload, reliable);
}

void rengine::NetServer::kick(PeerId peer, DisconnectReason reason)
{
    auto it = _peers.find(peer);
    if (it == _peers.end() || it->second.closing)
        return;
    it->second.closing = true;
    _closing.push_back({peer, reason, true});
}

std::string rengine::NetServer::peerName(PeerId peer) const
{
    auto it = _peers.find(peer);
    return it == _peers.end() ? std::string() : it->second.name;
}

std::chrono::milliseconds rengine::NetServer::rtt(PeerId peer) const
{
    auto it = _peers.find(peer);
    if (it == _peers.end())
        return std::chrono::milliseconds(0);
    return std::chrono::duration_cast<std::chrono::milliseconds>(it->second.connection.rtt());
}

std::uint32_t rengine::NetServer::lastInputSeq(PeerId peer) const
{
    auto it = _peers.find(peer);
    return it == _peers.end() ? 0 : it->second.lastAppliedInput;
}

rengine::net::NetStats rengine::NetServer::stats() const
{
    net::NetStats total = _closedStats;
    for (auto const &[id, peer] : _peers) {
        auto const &s = peer.connection.stats();
        total.packetsSent += s.packetsSent;
        total.packetsReceived += s.packetsReceived;
        total.bytesSent += s.bytesSent;
        total.bytesReceived += s.bytesReceived;
        total.resent += s.resent;
    }
    return total;
}

void rengine::NetServer::beginTick()
{
    if (!_listening)
        return;
    auto const now = Clock::now();

    while (auto datagram = _socket.poll())
        handleDatagram(*datagram, now);
    for (auto &[id, peer] : _peers)
        while (!peer.closing)
            if (auto message = peer.connection.poll())
                dispatch(peer, *message);
            else
                break;
    for (auto &[id, peer] : _peers) {
        if (peer.closing)
            continue;
        if (peer.connection.isTimedOut(now)) {
            peer.closing = true;
            _closing.push_back({id, DisconnectReason::Timeout, false});
        }
    }
    processCloses();
    applyInputs();
}

void rengine::NetServer::endTick()
{
    if (!_listening)
        return;
    _replication.update();
    auto const now = Clock::now();
    for (auto &[id, peer] : _peers) {
        if (peer.closing)
            continue;
        peer.connection.update(now);
        if (peer.connection.hasFailed())
            kick(id, DisconnectReason::Overflow);
        flush(peer);
    }
    processCloses();
}

void rengine::NetServer::handleDatagram(net::Datagram const &datagram, Clock::time_point now)
{
    net::PacketHeader header;
    auto const status = net::readHeader(datagram.data, header);
    auto found = _byAddress.find(datagram.from);
    Peer *peer = found == _byAddress.end() ? nullptr : &_peers.at(found->second);
    std::span<const std::uint8_t> payload(datagram.data);

    if (status == net::HeaderStatus::BadVersion && header.msgId == net::msg::ConnectRequest && !peer) {
        net::ConnectRequest request;
        if (net::fromBytes(payload.subspan(net::HEADER_SIZE), request))
            reject(datagram.from, request.nonce, DisconnectReason::VersionMismatch);
        return;
    }
    if (status != net::HeaderStatus::Ok) {
        if (peer)
            noteMalformed(*peer, now);
        return;
    }
    payload = payload.subspan(net::HEADER_SIZE);
    if (header.msgId == net::msg::ConnectRequest) {
        handleConnect(datagram.from, peer, header, payload, now);
        return;
    }
    // Unknown sender, or a token that does not match the address: silently dropped.
    if (!peer || peer->closing || header.token != peer->connection.token())
        return;
    if (!notePacket(*peer, now))
        return;
    bool const allowed = header.msgId == net::msg::Disconnect || header.msgId == net::msg::Ping
        || header.msgId == net::msg::Pong || header.msgId == net::msg::Ack || header.msgId == net::msg::Input
        || _messages.isKnown(header.msgId);
    if (!allowed) {
        noteMalformed(*peer, now);
        return;
    }
    peer->connection.receive(header, payload, now);
}

void rengine::NetServer::handleConnect(net::NetAddress const &from, Peer *existing, net::PacketHeader const &header,
    std::span<const std::uint8_t> payload, Clock::time_point now)
{
    net::ConnectRequest request;

    if (header.token != 0 || !net::fromBytes(payload, request))
        return;
    if (existing) {
        // Our accept was lost: answer again with the same session.
        if (existing->nonce == request.nonce && !existing->closing) {
            existing->connection.send(net::msg::ConnectAccept, net::toBytes(net::ConnectAccept{request.nonce,
                existing->id, static_cast<std::uint8_t>(_engine.getConfig().tickRate),
                static_cast<std::uint8_t>(_engine.getConfig().snapshotRate)}), false, now);
            flush(*existing);
            return;
        }
        // Same address, new nonce: the client restarted. The old session is gone.
        closeNow(existing->id, DisconnectReason::Timeout, false, true);
    }
    if (request.gameId != _engine.getConfig().gameId)
        return reject(from, request.nonce, DisconnectReason::WrongGame);
    if (_peers.size() >= _maxPeers)
        return reject(from, request.nonce, DisconnectReason::ServerFull);
    if (request.name.empty())
        request.name = "Player";

    std::uint32_t token = 0;
    while (token == 0)
        token = static_cast<std::uint32_t>(_rng());
    PeerId const id = allocatePeerId();
    Peer &peer = _peers.try_emplace(id, id, from, request.nonce, request.name, token, now).first->second;
    _peerIds.push_back(id);
    _byAddress[from] = id;
    peer.connection.send(net::msg::ConnectAccept, net::toBytes(net::ConnectAccept{request.nonce, id,
        static_cast<std::uint8_t>(_engine.getConfig().tickRate),
        static_cast<std::uint8_t>(_engine.getConfig().snapshotRate)}), false, now);
    flush(peer);
    std::cout << "[Network] " << peer.name << " connected from " << from.toString() << " (peer " << id << ")" << std::endl;
    _replication.onPeerConnected(id);
    _engine.getEventBus().publish(PeerConnected{id, peer.name});
}

void rengine::NetServer::dispatch(Peer &peer, net::Connection::Message const &message)
{
    switch (message.id) {
        case net::msg::Disconnect:
            peer.closing = true;
            _closing.push_back({peer.id, DisconnectReason::Quit, false});
            return;
        case net::msg::Input: {
            net::InputMessage input;
            if (net::fromBytes(message.payload, input))
                pushInputs(peer, input);
            else
                noteMalformed(peer, Clock::now());
            return;
        }
        default:
            if (message.id < net::msg::FIRST_USER_ID
                || !_messages.dispatch(message.id, message.payload, peer.id, _engine.getEventBus()))
                noteMalformed(peer, Clock::now());
    }
}

void rengine::NetServer::pushInputs(Peer &peer, net::InputMessage const &input)
{
    // Newest first on the wire: queue the ones we have not seen, oldest first.
    for (auto it = input.frames.rbegin(); it != input.frames.rend(); ++it) {
        if (it->seq <= peer.lastQueuedInput)
            continue;
        peer.inputs.push_back(*it);
        peer.lastQueuedInput = it->seq;
    }
    while (peer.inputs.size() > MAX_QUEUED_INPUTS)
        peer.inputs.pop_front();
}

void rengine::NetServer::applyInputs()
{
    auto &r = _engine.getRegistry();
    auto const &owners = r.getComponents<NetOwner>();
    auto &actions = r.getComponents<ActionState>();

    // One input per tick and per client; without a new one, the last stays held.
    for (auto &[id, peer] : _peers) {
        while (peer.inputs.size() > MAX_INPUT_LAG)
            peer.inputs.pop_front();
        if (!peer.inputs.empty()) {
            peer.actions = peer.inputs.front().actions;
            peer.lastAppliedInput = peer.inputs.front().seq;
            peer.inputs.pop_front();
        }
    }
    for (std::size_t i = 0; i < owners.size() && i < actions.size(); ++i) {
        if (!owners[i] || !actions[i])
            continue;
        auto it = _peers.find(owners[i]->peer);
        actions[i]->set(it == _peers.end() ? 0 : it->second.actions);
    }
}

bool rengine::NetServer::notePacket(Peer &peer, Clock::time_point now)
{
    if (now - peer.floodWindowStart >= std::chrono::seconds(1)) {
        peer.floodWindowStart = now;
        peer.packetsInWindow = 0;
    }
    if (++peer.packetsInWindow > MAX_PACKETS_PER_SECOND) {
        kick(peer.id, DisconnectReason::Flood);
        return false;
    }
    return true;
}

void rengine::NetServer::noteMalformed(Peer &peer, Clock::time_point now)
{
    if (now - peer.malformedWindowStart >= MALFORMED_WINDOW) {
        peer.malformedWindowStart = now;
        peer.malformed = 0;
    }
    if (++peer.malformed > MAX_MALFORMED)
        kick(peer.id, DisconnectReason::Malformed);
}

void rengine::NetServer::reject(net::NetAddress const &to, std::uint64_t nonce, DisconnectReason reason)
{
    // Sent without a session; smaller than the request, so it cannot be used for amplification.
    std::vector<std::uint8_t> datagram;
    net::PacketHeader header;
    header.msgId = net::msg::ConnectReject;
    net::writeHeader(datagram, header);
    net::ByteWriter writer(datagram);
    writer(net::ConnectReject{nonce, reason});
    _socket.send(to, std::move(datagram));
}

void rengine::NetServer::flush(Peer &peer)
{
    for (auto &datagram : peer.connection.takeOutgoing())
        _socket.send(peer.address, std::move(datagram));
}

void rengine::NetServer::processCloses()
{
    while (!_closing.empty()) {
        auto pending = std::exchange(_closing, {});
        for (auto const &close : pending)
            closeNow(close.peer, close.reason, close.notify, true);
    }
}

void rengine::NetServer::closeNow(PeerId id, DisconnectReason reason, bool notify, bool publish)
{
    auto it = _peers.find(id);
    if (it == _peers.end())
        return;
    Peer &peer = it->second;
    if (notify) {
        // Unreliable, so sent a few times: the peer may be gone already.
        auto const disconnect = net::toBytes(net::Disconnect{reason});
        for (int i = 0; i < FAREWELL_COPIES; ++i)
            peer.connection.send(net::msg::Disconnect, disconnect, false, Clock::now());
        flush(peer);
    }
    auto const &s = peer.connection.stats();
    _closedStats.packetsSent += s.packetsSent;
    _closedStats.packetsReceived += s.packetsReceived;
    _closedStats.bytesSent += s.bytesSent;
    _closedStats.bytesReceived += s.bytesReceived;
    _closedStats.resent += s.resent;
    std::string const name = peer.name;
    std::cout << "[Network] " << name << " (peer " << id << ") disconnected: " << toString(reason) << std::endl;
    _byAddress.erase(peer.address);
    _peers.erase(it);
    std::erase(_peerIds, id);
    if (publish)
        _engine.getEventBus().publish(PeerDisconnected{id, name, reason});
}

rengine::PeerId rengine::NetServer::allocatePeerId()
{
    while (_nextPeerId == NO_PEER || _peers.contains(_nextPeerId))
        ++_nextPeerId;
    return _nextPeerId++;
}
