/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ServerConnection
*/

#include <iostream>
#include <random>
#include <thread>
#include "ServerConnection.hpp"
#include "OpcodeTable.hpp"

bool rtype::ServerConnection::connect(std::string const &host, std::string const &port, std::string name)
{
    if (!_net.connect(host, port))
        return false;
    _name = std::move(name);
    _nonce = std::mt19937_64(std::random_device{}())();
    _cookie.reset();
    _connection.reset();
    _state = rtnp::SessionState::Handshake;
    _status = Status::Connecting;
    _handshakeStart = Clock::now();
    sendHandshake(_handshakeStart);
    return true;
}

void rtype::ServerConnection::update(TimePoint now)
{
    while (auto packet = _net.pollPacket()) {
        if (packet->sender == _net.remoteEndpoint())
            handleDatagram(packet->data, now);
    }
    if (_status == Status::Connecting) {
        if (now - _handshakeStart >= HANDSHAKE_TIMEOUT)
            return closeWith("no answer from the server");
        if (now - _lastHandshakeSend >= HANDSHAKE_RESEND)
            sendHandshake(now);
    }
    if (_status != Status::Connected || !_connection)
        return;
    if (_connection->isTimedOut(now))
        return closeWith(rtnp::reasonToString(rtnp::Reason::Timeout));
    _connection->update(now);
    for (auto const &datagram : _connection->takeOutgoing())
        sendRaw(datagram);
}

std::optional<rtnp::Message> rtype::ServerConnection::poll()
{
    while (_connection) {
        auto message = _connection->poll();
        if (!message)
            return std::nullopt;
        if (auto const *bye = std::get_if<rtnp::Disconnect>(&*message)) {
            closeWith(rtnp::reasonToString(bye->reason));
            return std::nullopt;
        }
        if (rtnp::opcodeInfo(rtnp::opcodeOf(*message)).allowedIn(_state))
            return message;
    }
    return std::nullopt;
}

void rtype::ServerConnection::send(rtnp::Message const &message)
{
    if (_status != Status::Connected || !_connection)
        return;
    if (!_connection->send(message, Clock::now()))
        closeWith("too many messages waiting to be sent");
}

void rtype::ServerConnection::disconnect(rtnp::Reason reason)
{
    if (_status != Status::Connected || !_connection)
        return;
    auto const datagram = rtnp::encodeStandalone(rtnp::Disconnect{.reason = reason}, _connection->sessionToken());
    for (int i = 0; i < 3; ++i) {
        if (i > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        sendRaw(datagram);
        _net.update(); // the socket is asynchronous: let it send now
    }
    closeWith(rtnp::reasonToString(reason));
}

// Same validation pipeline as the server (section 8), for S->C packets.
void rtype::ServerConnection::handleDatagram(std::span<const std::uint8_t> data, TimePoint now)
{
    rtnp::RawPacket raw;

    if (rtnp::readPacket(data, rtnp::Direction::ToClient, raw) != rtnp::PacketError::None)
        return;
    if (raw.info->isHandshake()) {
        if (raw.header.sessionToken != 0 || _status != Status::Connecting)
            return;
        if (auto message = rtnp::decode(raw.info->opcode, raw.payload))
            handleHandshake(*message, now);
        return;
    }
    if (!_connection || raw.header.sessionToken != _connection->sessionToken())
        return;
    auto message = rtnp::decode(raw.info->opcode, raw.payload);
    if (!message)
        return;
    if (!raw.info->reliable && !raw.info->allowedIn(_state))
        return;
    _connection->receive(raw.header, std::move(*message), now);
}

void rtype::ServerConnection::handleHandshake(rtnp::Message const &message, TimePoint now)
{
    // Replies whose nonce is not ours are ignored.
    if (auto const *challenge = std::get_if<rtnp::ConnectChallenge>(&message)) {
        if (challenge->clientNonce != _nonce)
            return;
        _cookie = challenge->cookie;
        sendHandshake(now);
    } else if (auto const *accept = std::get_if<rtnp::ConnectAccept>(&message)) {
        if (accept->clientNonce != _nonce)
            return;
        _connection.emplace(accept->sessionToken, now);
        _clientId = accept->clientId;
        _status = Status::Connected;
        _state = rtnp::SessionState::Lobby;
        std::cout << "[Client] connected as client " << _clientId << std::endl;
    } else if (auto const *reject = std::get_if<rtnp::ConnectReject>(&message)) {
        if (reject->clientNonce != _nonce)
            return;
        closeWith(std::string("rejected: ") + rtnp::reasonToString(reject->reason));
    }
}

void rtype::ServerConnection::sendHandshake(TimePoint now)
{
    // Resends the last handshake packet: REQUEST until challenged, then RESPONSE.
    if (_cookie)
        sendRaw(rtnp::encodeStandalone(rtnp::ConnectResponse{.clientNonce = _nonce, .cookie = *_cookie, .name = _name}));
    else
        sendRaw(rtnp::encodeStandalone(rtnp::ConnectRequest{.clientNonce = _nonce}));
    _lastHandshakeSend = now;
}

void rtype::ServerConnection::sendRaw(std::vector<std::uint8_t> const &datagram)
{
    _net.send(datagram);
}

void rtype::ServerConnection::closeWith(std::string reason)
{
    if (_status == Status::Closed)
        return;
    _status = Status::Closed;
    _closeReason = std::move(reason);
    _connection.reset();
    std::cout << "[Client] disconnected: " << _closeReason << std::endl;
}
