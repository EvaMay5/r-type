/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetClient
*/

#include <cmath>
#include <iostream>
#include <random>
#include "NetClient.hpp"
#include "Engine.hpp"

rengine::NetClient::NetClient(Engine &engine) :
    _engine(engine), _messages(engine.getMessages()), _replication(engine)
{}

rengine::NetClient::~NetClient()
{
    disconnect();
}

bool rengine::NetClient::connect(std::string const &host, std::string const &port, std::string const &name)
{
    disconnect();
    auto address = net::UdpSocket::resolve(host, port);
    if (!address || !_socket.open())
        return false;
    _server = *address;
    _name = name.substr(0, net::MAX_NAME_LENGTH);
    for (char &c : _name)
        if (c < 0x20 || c > 0x7E)
            c = '?';
    std::random_device device;
    _nonce = (static_cast<std::uint64_t>(device()) << 32) | device();
    _status = Status::Connecting;
    _handshakeStart = Clock::now();
    _lastRequest = {};
    _nextInputSeq = 1;
    _inputHistory.clear();
    _hasClockOffset = false;
    std::cout << "[Network] connecting to " << _server.toString() << "..." << std::endl;
    return true;
}

void rengine::NetClient::disconnect()
{
    if (_status != Status::Disconnected)
        close(DisconnectReason::Quit, true);
}

void rengine::NetClient::sendRaw(std::uint8_t msgId, std::span<const std::uint8_t> payload, bool reliable)
{
    if (_status != Status::Connected)
        return;
    if (!_connection->send(msgId, payload, reliable, Clock::now()) && _connection->hasFailed())
        close(DisconnectReason::Overflow, true);
}

std::chrono::milliseconds rengine::NetClient::rtt() const
{
    if (!_connection)
        return std::chrono::milliseconds(0);
    return std::chrono::duration_cast<std::chrono::milliseconds>(_connection->rtt());
}

rengine::net::NetStats rengine::NetClient::stats() const
{
    net::NetStats total = _closedStats;
    if (_connection) {
        auto const &s = _connection->stats();
        total.packetsSent += s.packetsSent;
        total.packetsReceived += s.packetsReceived;
        total.bytesSent += s.bytesSent;
        total.bytesReceived += s.bytesReceived;
        total.resent += s.resent;
    }
    return total;
}

double rengine::NetClient::serverTime() const
{
    return localTicks(Clock::now()) + _clockOffset;
}

void rengine::NetClient::beginTick()
{
    if (_status == Status::Disconnected)
        return;
    auto const now = Clock::now();

    while (_status != Status::Disconnected) {
        auto datagram = _socket.poll();
        if (!datagram)
            break;
        handleDatagram(*datagram, now);
    }
    while (_status == Status::Connected) {
        auto message = _connection->poll();
        if (!message)
            break;
        dispatch(*message);
    }
    if (_status == Status::Connecting && now - _handshakeStart > HANDSHAKE_TIMEOUT)
        close(DisconnectReason::ConnectFailed, false);
    else if (_status == Status::Connected && (_connection->isTimedOut(now) || _connection->hasFailed()))
        close(DisconnectReason::Timeout, false);
}

void rengine::NetClient::endTick()
{
    auto const now = Clock::now();

    if (_status == Status::Connecting && now - _lastRequest >= HANDSHAKE_RESEND)
        sendRequest(now);
    if (_status != Status::Connected)
        return;
    sendInput(now);
    _connection->update(now);
    flush();
}

void rengine::NetClient::handleDatagram(net::Datagram const &datagram, Clock::time_point now)
{
    net::PacketHeader header;

    // Only the server we connected to may talk to us.
    if (!(datagram.from == _server) || net::readHeader(datagram.data, header) != net::HeaderStatus::Ok)
        return;
    auto const payload = std::span<const std::uint8_t>(datagram.data).subspan(net::HEADER_SIZE);
    if (_status == Status::Connecting) {
        if (header.msgId == net::msg::ConnectAccept) {
            net::ConnectAccept accept;
            if (!net::fromBytes(payload, accept) || accept.nonce != _nonce || header.token == 0)
                return;
            _connection.emplace(header.token, now);
            _connection->receive(header, payload, now);
            _self = accept.peer;
            _status = Status::Connected;
            std::cout << "[Network] connected as peer " << _self << std::endl;
            _engine.getEventBus().publish(ConnectedToServer{_self});
        } else if (header.msgId == net::msg::ConnectReject) {
            net::ConnectReject reject;
            if (net::fromBytes(payload, reject) && reject.nonce == _nonce)
                close(reject.reason, false);
        }
        return;
    }
    if (header.token != _connection->token())
        return;
    _connection->receive(header, payload, now);
}

void rengine::NetClient::dispatch(net::Connection::Message const &message)
{
    bool ok = true;

    switch (message.id) {
        case net::msg::Disconnect: {
            net::Disconnect disconnect;
            close(net::fromBytes(message.payload, disconnect) ? disconnect.reason : DisconnectReason::Quit, false);
            return;
        }
        case net::msg::ConnectAccept: // a copy of the one we already got
            return;
        case net::msg::Spawn:
            ok = _replication.onSpawn(message.payload);
            break;
        case net::msg::Destroy:
            ok = _replication.onDestroy(message.payload);
            break;
        case net::msg::Snapshot:
            ok = _replication.onSnapshot(message.payload);
            if (ok && _replication.newestTick()) {
                double const offset = *_replication.newestTick() - localTicks(Clock::now());
                // Smoothed, so network jitter does not shake the interpolation;
                // a big jump (server restarted, long freeze) is taken at once.
                if (!_hasClockOffset || std::abs(offset - _clockOffset) > _engine.getConfig().tickRate) {
                    _clockOffset = offset;
                    _hasClockOffset = true;
                } else if (offset > _clockOffset) {
                    _clockOffset += (offset - _clockOffset) * 0.2;
                } else {
                    _clockOffset += (offset - _clockOffset) * 0.02;
                }
            }
            break;
        default:
            ok = message.id >= net::msg::FIRST_USER_ID
                && _messages.dispatch(message.id, message.payload, NO_PEER, _engine.getEventBus());
    }
    if (!ok)
        std::cerr << "[Network] ignored a malformed message (id " << static_cast<int>(message.id) << ")" << std::endl;
}

void rengine::NetClient::sendRequest(Clock::time_point now)
{
    std::vector<std::uint8_t> datagram;
    net::PacketHeader header;
    header.msgId = net::msg::ConnectRequest;
    net::writeHeader(datagram, header);
    net::ByteWriter writer(datagram);
    writer(net::ConnectRequest{_engine.getConfig().gameId, _nonce, _name});
    _socket.send(_server, std::move(datagram));
    _lastRequest = now;
}

void rengine::NetClient::sendInput(Clock::time_point now)
{
    std::uint32_t const actions = _inputSource ? _inputSource() : 0;

    _inputHistory.push_front(net::InputFrame{_nextInputSeq++, actions});
    while (_inputHistory.size() > net::INPUT_REDUNDANCY)
        _inputHistory.pop_back();
    net::InputMessage input{{_inputHistory.begin(), _inputHistory.end()}};
    _connection->send(net::msg::Input, net::toBytes(input), false, now);
}

void rengine::NetClient::flush()
{
    for (auto &datagram : _connection->takeOutgoing())
        _socket.send(_server, std::move(datagram));
}

void rengine::NetClient::close(DisconnectReason reason, bool notify)
{
    if (_status == Status::Disconnected)
        return;
    if (notify && _status == Status::Connected) {
        auto const disconnect = net::toBytes(net::Disconnect{reason});
        for (int i = 0; i < FAREWELL_COPIES; ++i)
            _connection->send(net::msg::Disconnect, disconnect, false, Clock::now());
        flush();
    }
    if (_connection) {
        auto const &s = _connection->stats();
        _closedStats.packetsSent += s.packetsSent;
        _closedStats.packetsReceived += s.packetsReceived;
        _closedStats.bytesSent += s.bytesSent;
        _closedStats.bytesReceived += s.bytesReceived;
        _closedStats.resent += s.resent;
    }
    _socket.close();
    _connection.reset();
    _replication.clear();
    _status = Status::Disconnected;
    _self = NO_PEER;
    std::cout << "[Network] disconnected: " << toString(reason) << std::endl;
    _engine.getEventBus().publish(DisconnectedFromServer{reason});
}

double rengine::NetClient::localTicks(Clock::time_point now) const
{
    return std::chrono::duration<double>(now - _epoch).count() * _engine.getConfig().tickRate;
}
