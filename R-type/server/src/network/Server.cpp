/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Server
*/

#include <iostream>
#include "Server.hpp"
#include "Codec.hpp"
#include "NetworkReceiveSystem.hpp"
#include "PlayerControlSystem.hpp"
#include "EnemySpawnSystem.hpp"
#include "SnapshotSystem.hpp"
#include "NetworkSendSystem.hpp"

using asio::ip::udp;

rtype::Server::Server(std::uint16_t port) :
    _port(port),
    _engine({.tickRate = rtnp::TICK_RATE, .worldSize = {rtnp::PLAYFIELD_WIDTH, rtnp::PLAYFIELD_HEIGHT}}),
    _game(_engine),
    _lobby(_sessions, _game)
{
    // Headless: the only module the server needs is the network.
    _engine.addModule<rengine::NetworkManager>();

    using rengine::SystemStage;
    _engine.registerSystem(std::make_unique<NetworkReceiveSystem>(*this), SystemStage::PreUpdate);
    _engine.registerSystem(std::make_unique<PlayerControlSystem>(), SystemStage::PreUpdate);
    _engine.registerSystem(std::make_unique<EnemySpawnSystem>(_game), SystemStage::PostUpdate);
    _engine.registerSystem(std::make_unique<SnapshotSystem>(_game), SystemStage::PostUpdate);
    _engine.registerSystem(std::make_unique<NetworkSendSystem>(*this), SystemStage::PostUpdate);
}

bool rtype::Server::run()
{
    if (!_engine.getModule<rengine::NetworkManager>().host(_port))
        return false;
    std::cout << "[Server] listening on UDP port " << _port << " (" << int(rtnp::TICK_RATE) << " ticks/s)" << std::endl;
    _engine.run([this](rengine::Engine &) { tick(); });
    std::cout << "[Server] stopped" << std::endl;
    return true;
}

// Runs before the systems.
void rtype::Server::tick()
{
    TimePoint const now = Clock::now();

    if (_stopRequested && !_stopping)
        beginShutdown(now);
    _lobby.update(now);
    _game.update();
}

void rtype::Server::flush(TimePoint now)
{
    maintain(now);
    processCloses(now);
    sendFarewells(now);
    if (_stopping && _farewells.empty())
        _engine.quit();
}

void rtype::Server::receive(TimePoint now)
{
    auto &net = _engine.getModule<rengine::NetworkManager>();

    while (auto packet = net.pollPacket())
        handleDatagram(packet->sender, packet->data, now);
}

// Validation pipeline, section 8. A bad packet is dropped silently.
void rtype::Server::handleDatagram(udp::endpoint const &from, std::span<const std::uint8_t> data, TimePoint now)
{
    Session *known = _sessions.findByEndpoint(from);
    rtnp::RawPacket raw;

    if (known)
        notePacket(*known, now);

    // Steps 1-4: size, header, length, opcode, direction.
    rtnp::PacketError const error = rtnp::readPacket(data, rtnp::Direction::ToServer, raw);
    if (error == rtnp::PacketError::VersionMismatch)
        return handleVersionMismatch(from, raw, data, now);
    if (error != rtnp::PacketError::None) {
        if (known)
            noteMalformed(*known, now);
        return;
    }

    // Step 5: handshake opcodes need token 0, the others a matching session.
    if (raw.info->isHandshake()) {
        if (raw.header.sessionToken != 0) {
            if (known)
                noteMalformed(*known, now);
            return;
        }
        return handleHandshake(from, raw, now);
    }
    Session *session = _sessions.find(raw.header.sessionToken, from);
    if (!session)
        return;

    // Steps 7-8: payload bounds and parsing.
    auto message = rtnp::decode(raw.info->opcode, raw.payload);
    if (!message)
        return noteMalformed(*session, now);

    // Step 6 for unreliable messages: wrong state = dropped, not acknowledged.
    // Reliable ones are state-checked when delivered in order (see dispatch),
    // so an in-flight message never blocks the reliable stream.
    if (!raw.info->reliable && !raw.info->allowedIn(session->state))
        return;
    session->connection.receive(raw.header, std::move(*message), now);
}

void rtype::Server::handleHandshake(udp::endpoint const &from, rtnp::RawPacket const &raw, TimePoint now)
{
    if (!_guard.allow(from.address(), now))
        return;
    auto message = rtnp::decode(raw.info->opcode, raw.payload);
    if (!message)
        return;

    if (auto const *request = std::get_if<rtnp::ConnectRequest>(&*message)) {
        // Stateless: nothing is stored until the cookie comes back.
        sendTo(from, rtnp::encodeStandalone(rtnp::ConnectChallenge{
            .clientNonce = request->clientNonce, .cookie = _guard.cookie(from, request->clientNonce, now)}));
        return;
    }
    auto const *response = std::get_if<rtnp::ConnectResponse>(&*message);
    if (!response || !_guard.verify(from, response->clientNonce, response->cookie, now))
        return;

    if (Session *existing = _sessions.findByEndpoint(from)) {
        // Lost CONNECT_ACCEPT: answer the same again (idempotent).
        if (existing->nonce == response->clientNonce)
            return sendAccept(*existing);
        // Same address, new nonce: the client restarted. Drop the old session.
        close(*existing, rtnp::Reason::Quit, false);
    }
    Session *session = _sessions.create(from, response->clientNonce, response->name, now);
    if (!session) {
        sendTo(from, rtnp::encodeStandalone(rtnp::ConnectReject{
            .clientNonce = response->clientNonce, .reason = rtnp::Reason::ServerFull}));
        return;
    }
    std::cout << "[Server] " << session->name << " connected from " << from << " (client " << session->clientId << ")"
              << std::endl;
    sendAccept(*session);
}

void rtype::Server::handleVersionMismatch(udp::endpoint const &from, rtnp::RawPacket const &raw,
    std::span<const std::uint8_t> data, TimePoint now)
{
    // The only packet answered despite a failed header check (section 7.1).
    constexpr std::size_t NONCE_SIZE = 8;

    if (raw.header.opcode != static_cast<std::uint8_t>(rtnp::Opcode::ConnectRequest)
        || data.size() < rtnp::HEADER_SIZE + NONCE_SIZE || !_guard.allow(from.address(), now))
        return;
    std::uint64_t nonce = 0;
    rtnp::Reader(data.subspan(rtnp::HEADER_SIZE, NONCE_SIZE)).u64(nonce);
    sendTo(from, rtnp::encodeStandalone(rtnp::ConnectReject{.clientNonce = nonce, .reason = rtnp::Reason::VersionMismatch}));
}

void rtype::Server::deliver(TimePoint now)
{
    for (auto &session : _sessions.all()) {
        while (auto message = session->connection.poll())
            dispatch(*session, *message, now);
    }
}

void rtype::Server::dispatch(Session &session, rtnp::Message const &message, TimePoint now)
{
    // Valid but no longer allowed in this state (e.g. a ROOM_STATE-era
    // message after leaving): already acknowledged, ignored.
    if (!rtnp::opcodeInfo(rtnp::opcodeOf(message)).allowedIn(session.state))
        return;
    if (auto const *disconnect = std::get_if<rtnp::Disconnect>(&message)) {
        std::cout << "[Server] " << session.name << " left (" << rtnp::reasonToString(disconnect->reason) << ")"
                  << std::endl;
        _closing.push_back({session.clientId, disconnect->reason, false});
        return;
    }
    // Step 9: semantics.
    if (!_lobby.handle(session, message))
        noteMalformed(session, now);
}

void rtype::Server::maintain(TimePoint now)
{
    for (auto &session : _sessions.all()) {
        if (session->connection.isTimedOut(now)) {
            _closing.push_back({session->clientId, rtnp::Reason::Timeout, true});
            continue;
        }
        if (session->connection.hasOverflowed()) {
            _closing.push_back({session->clientId, rtnp::Reason::Timeout, true});
            continue;
        }
        session->connection.update(now);
        for (auto const &datagram : session->connection.takeOutgoing())
            sendTo(session->endpoint, datagram);
    }
}

void rtype::Server::processCloses(TimePoint)
{
    for (auto const &pending : std::exchange(_closing, {})) {
        if (Session *session = _sessions.findById(pending.clientId)) {
            if (pending.reason != rtnp::Reason::Quit)
                std::cout << "[Server] closing " << session->name << ": " << rtnp::reasonToString(pending.reason)
                          << std::endl;
            close(*session, pending.reason, pending.notify);
        }
    }
}

void rtype::Server::sendFarewells(TimePoint now)
{
    for (auto &farewell : _farewells) {
        if (now < farewell.next)
            continue;
        sendTo(farewell.endpoint, farewell.datagram);
        --farewell.remaining;
        farewell.next = now + FAREWELL_INTERVAL;
    }
    std::erase_if(_farewells, [](Farewell const &f) { return f.remaining <= 0; });
}

void rtype::Server::beginShutdown(TimePoint)
{
    std::cout << "[Server] shutting down" << std::endl;
    _stopping = true;
    for (auto &session : _sessions.all())
        _closing.push_back({session->clientId, rtnp::Reason::ServerShutdown, true});
}

void rtype::Server::noteMalformed(Session &session, TimePoint now)
{
    if (now - session.malformedWindowStart >= MALFORMED_WINDOW) {
        session.malformedWindowStart = now;
        session.malformedCount = 0;
    }
    if (++session.malformedCount == MAX_MALFORMED)
        _closing.push_back({session.clientId, rtnp::Reason::KickedMalformed, true});
}

void rtype::Server::notePacket(Session &session, TimePoint now)
{
    if (now - session.floodWindowStart >= std::chrono::seconds(1)) {
        session.floodSeconds = session.packetCount > MAX_PACKETS_PER_SECOND ? session.floodSeconds + 1 : 0;
        session.floodWindowStart = now;
        session.packetCount = 0;
        if (session.floodSeconds == MAX_FLOOD_SECONDS)
            _closing.push_back({session.clientId, rtnp::Reason::KickedFlood, true});
    }
    ++session.packetCount;
}

void rtype::Server::close(Session &session, rtnp::Reason reason, bool notify)
{
    if (notify) {
        _farewells.push_back(Farewell{
            .endpoint = session.endpoint,
            .datagram = rtnp::encodeStandalone(rtnp::Disconnect{.reason = reason}, session.token()),
            .remaining = FAREWELL_COPIES,
            .next = Clock::now()});
    }
    _lobby.leave(session);
    _sessions.remove(session.clientId);
}

void rtype::Server::sendAccept(Session const &session)
{
    sendTo(session.endpoint, rtnp::encodeStandalone(rtnp::ConnectAccept{
        .clientNonce = session.nonce,
        .sessionToken = session.token(),
        .clientId = session.clientId,
        .tickRate = rtnp::TICK_RATE,
        .snapshotRate = rtnp::SNAPSHOT_RATE}));
}

void rtype::Server::sendTo(udp::endpoint const &to, std::vector<std::uint8_t> const &datagram)
{
    _engine.getModule<rengine::NetworkManager>().sendTo(datagram, to);
}
