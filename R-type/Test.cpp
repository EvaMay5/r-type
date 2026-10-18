/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkTest
*/

#include <array>
#include <cstring>
#include <iostream>
#include <map>
#include <SFML/Graphics.hpp>
#include "NetworkTest.hpp"
#include "Engine.hpp"
#include "Controllable.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

namespace
{
    // --- Protocol -----------------------------------------------------------
    //
    // Client -> Server : Hello, Position, Bye
    // Server -> Client : Welcome (your id), Position (every player), Leave
    //
    // Structs are sent raw: fine for a local test, not for a real protocol
    // (no byte order / versioning).

    enum class MsgType : std::uint8_t {
        Hello = 1,
        Welcome,
        Position,
        Bye,
        Leave,
    };

#pragma pack(push, 1)
    struct Header {
        MsgType type;
        std::uint32_t id;
    };

    struct PositionMsg {
        Header header;
        float x;
        float y;
    };
#pragma pack(pop)

    constexpr unsigned int BLOCK_SIZE = 40;
    constexpr float SEND_INTERVAL = 1.f / 60.f;
    constexpr float HELLO_INTERVAL = 0.5f;
    constexpr float CLIENT_TIMEOUT = 3.f;

    const std::array<sf::Color, 8> PALETTE = {
        sf::Color::Red, sf::Color::Green, sf::Color::Blue, sf::Color::Yellow,
        sf::Color::Magenta, sf::Color::Cyan, sf::Color(255, 140, 0), sf::Color::White,
    };

    template <typename T>
    std::span<const std::uint8_t> asBytes(const T &msg)
    {
        return {reinterpret_cast<const std::uint8_t *>(&msg), sizeof(T)};
    }

    template <typename T>
    bool readAs(const rengine::Packet &packet, T &out)
    {
        if (packet.data.size() < sizeof(T))
            return false;
        std::memcpy(&out, packet.data.data(), sizeof(T));
        return true;
    }

    sf::Color colorFor(std::uint32_t id)
    {
        return PALETTE[(id - 1) % PALETTE.size()];
    }

    // Sprite only points to its texture, so the textures live here (map nodes
    // never move). One coloured square per player id: no asset file needed.
    using TextureCache = std::map<std::uint32_t, sf::Texture>;

    const sf::Texture &blockTexture(TextureCache &cache, std::uint32_t id)
    {
        if (auto it = cache.find(id); it != cache.end())
            return it->second;
        sf::Image image({BLOCK_SIZE, BLOCK_SIZE}, colorFor(id));
        return cache.emplace(id, sf::Texture(image)).first->second;
    }

    rengine::entity_t spawnBlock(rengine::Registry &r, TextureCache &cache, std::uint32_t id, float x, float y)
    {
        rengine::entity_t block = r.spawnEntity();

        r.addComponent(block, rengine::Sprite(blockTexture(cache, id)));
        r.addComponent(block, rengine::Transform(x, y));
        return block;
    }

    void setPosition(rengine::Registry &r, std::size_t entity, float x, float y)
    {
        auto &transform = r.getComponents<rengine::Transform>()[entity];

        if (transform)
            transform->position = {x, y};
    }

    sf::Vector2f spawnPointFor(std::uint32_t id)
    {
        return {50.f + static_cast<float>((id - 1) % 8) * (BLOCK_SIZE + 20.f), 50.f};
    }
}

// --- Server -------------------------------------------------------------------

int networktest::runServer(std::uint16_t port)
{
    struct Client {
        std::uint32_t id;
        std::size_t entity;
        sf::Vector2f position;
        sf::Clock lastSeen;
    };

    rengine::Engine engine({.title = "R-Type Server (network test)", .width = 800, .height = 600});
    rengine::Registry &r = engine.getRegistry();
    rengine::NetworkManager &net = engine.getNetworkManager();
    std::map<asio::ip::udp::endpoint, Client> clients;
    std::uint32_t nextId = 1;
    TextureCache textures;
    sf::Clock sendClock;

    if (!net.host(port))
        return 84;
    std::cout << "[Server] listening on port " << port << std::endl;

    auto removeClient = [&](auto it) {
        Header leave{MsgType::Leave, it->second.id};

        std::cout << "[Server] client " << it->second.id << " left" << std::endl;
        r.killEntity(r.entityFromIndex(it->second.entity));
        auto next = clients.erase(it);
        for (auto &[endpoint, client] : clients)
            net.sendTo(asBytes(leave), endpoint);
        return next;
    };

    engine.run([&](rengine::Engine &) {
        while (auto packet = net.pollPacket()) {
            Header header{};
            if (!readAs(*packet, header))
                continue;
            auto it = clients.find(packet->sender);

            if (header.type == MsgType::Hello) {
                if (it == clients.end()) {
                    std::uint32_t id = nextId++;
                    sf::Vector2f spawn = spawnPointFor(id);
                    rengine::entity_t block = spawnBlock(r, textures, id, spawn.x, spawn.y);
                    it = clients.emplace(packet->sender, Client{id, block, spawn, {}}).first;
                    std::cout << "[Server] client " << id << " joined from "
                              << packet->sender << std::endl;
                }
                // Sent again on every Hello, in case the previous Welcome was lost.
                net.sendTo(asBytes(Header{MsgType::Welcome, it->second.id}), packet->sender);
                continue;
            }
            if (it == clients.end())
                continue;
            it->second.lastSeen.restart();
            PositionMsg pos{};
            if (header.type == MsgType::Position && readAs(*packet, pos)) {
                it->second.position = {pos.x, pos.y};
                setPosition(r, it->second.entity, pos.x, pos.y);
            } else if (header.type == MsgType::Bye) {
                removeClient(it);
            }
        }

        for (auto it = clients.begin(); it != clients.end();) {
            if (it->second.lastSeen.getElapsedTime().asSeconds() > CLIENT_TIMEOUT)
                it = removeClient(it);
            else
                ++it;
        }

        // Broadcast every player's position to every client.
        if (sendClock.getElapsedTime().asSeconds() >= SEND_INTERVAL) {
            sendClock.restart();
            for (auto &[_, player] : clients) {
                PositionMsg pos{{MsgType::Position, player.id}, player.position.x, player.position.y};
                for (auto &[endpoint, __] : clients)
                    net.sendTo(asBytes(pos), endpoint);
            }
        }
    });
    return 0;
}

// --- Client -------------------------------------------------------------------

int networktest::runClient(const std::string &host, const std::string &port)
{
    rengine::Engine engine({.title = "R-Type Client (network test)", .width = 800, .height = 600});
    rengine::Registry &r = engine.getRegistry();
    rengine::NetworkManager &net = engine.getNetworkManager();
    std::optional<std::uint32_t> myId;
    std::optional<std::size_t> myBlock;
    std::map<std::uint32_t, std::size_t> others;
    TextureCache textures;
    sf::Clock helloClock;
    sf::Clock sendClock;

    if (!net.connect(host, port))
        return 84;
    std::cout << "[Client] connecting to " << host << ":" << port << "..." << std::endl;
    net.send(asBytes(Header{MsgType::Hello, 0}));

    engine.run([&](rengine::Engine &) {
        // UDP can drop packets: keep saying hello until the server answers.
        if (!myId && helloClock.getElapsedTime().asSeconds() >= HELLO_INTERVAL) {
            helloClock.restart();
            net.send(asBytes(Header{MsgType::Hello, 0}));
        }

        while (auto packet = net.pollPacket()) {
            Header header{};
            if (!readAs(*packet, header))
                continue;

            if (header.type == MsgType::Welcome && !myId) {
                sf::Vector2f spawn = spawnPointFor(header.id);
                rengine::entity_t block = spawnBlock(r, textures, header.id, spawn.x, spawn.y);
                r.addComponent(block, rengine::Velocity());
                r.addComponent(block, rengine::Controllable(3));
                myId = header.id;
                myBlock = block;
                engine.getGraphicsManager().window().setTitle(
                    "R-Type Client " + std::to_string(header.id) + " (network test)");
                std::cout << "[Client] joined as player " << header.id << std::endl;
            }

            PositionMsg pos{};
            if (header.type == MsgType::Position && readAs(*packet, pos) && header.id != myId) {
                auto it = others.find(header.id);
                if (it == others.end()) {
                    others[header.id] = spawnBlock(r, textures, header.id, pos.x, pos.y);
                    std::cout << "[Client] player " << header.id << " is here" << std::endl;
                } else {
                    setPosition(r, it->second, pos.x, pos.y);
                }
            }

            if (header.type == MsgType::Leave) {
                if (auto it = others.find(header.id); it != others.end()) {
                    r.killEntity(r.entityFromIndex(it->second));
                    others.erase(it);
                    std::cout << "[Client] player " << header.id << " left" << std::endl;
                }
            }
        }

        if (myId && sendClock.getElapsedTime().asSeconds() >= SEND_INTERVAL) {
            sendClock.restart();
            auto &transform = r.getComponents<rengine::Transform>()[*myBlock];
            if (transform) {
                PositionMsg pos{{MsgType::Position, *myId}, transform->position.x, transform->position.y};
                net.send(asBytes(pos));
            }
        }
    });

    // Window closed: tell the server right away instead of waiting for the timeout.
    if (myId) {
        net.send(asBytes(Header{MsgType::Bye, *myId}));
        net.update();
    }
    return 0;
}
