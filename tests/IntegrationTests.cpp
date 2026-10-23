/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** IntegrationTests
*/

#include <functional>
#include <map>
#include <set>
#include <utility>
#include <thread>
#include "Check.hpp"
#include "Engine.hpp"
#include "NetworkManager.hpp"
#include "FixedPoint.hpp"
#include "Server.hpp"
#include "ServerConnection.hpp"

using namespace std::chrono_literals;
using rtnp::SessionState;

namespace
{
    const std::string PORT = "47321";

    // A scripted client: the real ServerConnection, without a window.
    struct Bot {
        rengine::Engine engine;
        rtype::ServerConnection server{engine.addModule<rengine::NetworkManager>()};
        std::vector<rtnp::Message> inbox;
        std::optional<rtnp::RoomState> room;
        std::optional<rtnp::GameStart> start;
        std::map<std::uint32_t, rtnp::EntityState> entities;
        std::set<std::uint32_t> destroyed;
        std::uint32_t inputSeq = 1;
        std::uint8_t buttons = 0;
        std::uint8_t tap = 0;                  // OR'ed into the next input only
        std::optional<std::uint32_t> tapSeq;   // input_seq that carried it
        rtype::ServerConnection::TimePoint nextInput{};
        // (last_input_seq, x) of our ship in each snapshot.
        std::vector<std::pair<std::uint32_t, float>> track;
        bool playerLeftSeen = false;
        std::uint32_t wave = 0;

        void step()
        {
            engine.getModule<rengine::NetworkManager>().update();
            server.update(rtype::ServerConnection::Clock::now());
            while (auto m = server.poll()) {
                if (auto const *s = std::get_if<rtnp::RoomState>(&*m)) {
                    server.setState(SessionState::Room);
                    room = *s;
                } else if (auto const *g = std::get_if<rtnp::GameStart>(&*m)) {
                    start = *g;
                    server.send(rtnp::GameLoaded{});
                    server.setState(SessionState::InGame);
                } else if (auto const *snap = std::get_if<rtnp::WorldSnapshot>(&*m)) {
                    for (auto const &e : snap->entities) {
                        entities[e.entityId] = e;
                        if (e.entityId == myShipId())
                            track.emplace_back(snap->lastInputSeq, rtnp::fromPos(e.x));
                    }
                } else if (auto const *d = std::get_if<rtnp::EntityDestroy>(&*m)) {
                    for (auto const &e : d->entities) {
                        destroyed.insert(e.entityId);
                        entities.erase(e.entityId);
                    }
                } else if (auto const *ev = std::get_if<rtnp::GameEvent>(&*m)) {
                    if (ev->event == rtnp::GameEventType::PlayerLeft)
                        playerLeftSeen = true;
                    if (ev->event == rtnp::GameEventType::WaveStart)
                        wave = ev->param;
                }
                inbox.push_back(std::move(*m));
            }
            // One input per tick, like the real client.
            auto const now = rtype::ServerConnection::Clock::now();
            if (server.state() == SessionState::InGame && !entities.empty() && now >= nextInput) {
                nextInput = now + 15ms;
                if (tap)
                    tapSeq = inputSeq;
                server.send(rtnp::PlayerInput{.inputs = {{inputSeq++, static_cast<std::uint8_t>(buttons | std::exchange(tap, 0))}}});
            }
        }

        std::optional<std::uint32_t> myShipId() const
        {
            if (!start)
                return std::nullopt;
            for (auto const &p : start->players) {
                if (p.slot == start->yourSlot)
                    return p.shipEntityId;
            }
            return std::nullopt;
        }

        template <typename T>
        std::optional<T> last() const
        {
            for (auto it = inbox.rbegin(); it != inbox.rend(); ++it) {
                if (auto const *m = std::get_if<T>(&*it))
                    return *m;
            }
            return std::nullopt;
        }

        std::optional<rtnp::EntityState> myShip() const
        {
            if (!start)
                return std::nullopt;
            for (auto const &p : start->players) {
                if (p.slot == start->yourSlot && entities.contains(p.shipEntityId))
                    return entities.at(p.shipEntityId);
            }
            return std::nullopt;
        }
    };

    // Steps every bot until `done` or the timeout.
    bool runUntil(std::vector<Bot *> const &bots, std::function<bool()> const &done, std::chrono::milliseconds timeout = 3s)
    {
        auto const deadline = std::chrono::steady_clock::now() + timeout;

        while (std::chrono::steady_clock::now() < deadline) {
            for (Bot *bot : bots)
                bot->step();
            if (done())
                return true;
            std::this_thread::sleep_for(5ms);
        }
        return false;
    }
}

TEST("two clients: handshake, lobby, game, inputs, leave")
{
    rtype::Server server(static_cast<std::uint16_t>(std::stoi(PORT)));
    std::thread serverThread([&server] { server.run(); });
    std::this_thread::sleep_for(100ms);

    Bot alice;
    Bot bob;
    REQUIRE(alice.server.connect("127.0.0.1", PORT, "Alice"));
    REQUIRE(bob.server.connect("127.0.0.1", PORT, "Bob"));
    std::vector<Bot *> both = {&alice, &bob};

    // Handshake: REQUEST -> CHALLENGE -> RESPONSE -> ACCEPT.
    REQUIRE(runUntil(both, [&] {
        return alice.server.state() == SessionState::Lobby && bob.server.state() == SessionState::Lobby;
    }));
    CHECK(alice.server.clientId() != bob.server.clientId());

    // Alice: empty room list -> creates the room.
    alice.server.send(rtnp::RoomListRequest{});
    REQUIRE(runUntil(both, [&] { return alice.last<rtnp::RoomList>().has_value(); }));
    CHECK(alice.last<rtnp::RoomList>()->rooms.empty());
    alice.server.send(rtnp::RoomCreate{.name = "Test room", .maxPlayers = 4});
    REQUIRE(runUntil(both, [&] { return alice.room.has_value(); }));

    // Only one room is hosted for now.
    bob.server.send(rtnp::RoomCreate{.name = "Second", .maxPlayers = 2});
    REQUIRE(runUntil(both, [&] { return bob.last<rtnp::Error>().has_value(); }));
    CHECK(bob.last<rtnp::Error>()->code == rtnp::Reason::TooManyRooms);

    // Bob joins: both get the full ROOM_STATE with 2 members.
    bob.server.send(rtnp::RoomJoin{.roomId = alice.room->roomId});
    REQUIRE(runUntil(both, [&] {
        return alice.room && alice.room->members.size() == 2 && bob.room && bob.room->members.size() == 2;
    }));
    CHECK(alice.room->ownerClientId == alice.server.clientId());

    // Garbage from a connected client is dropped silently, the session survives.
    for (int i = 0; i < 10; ++i)
        alice.engine.getModule<rengine::NetworkManager>().send(std::vector<std::uint8_t>(40, static_cast<std::uint8_t>(i)));

    // Both ready -> GAME_START with distinct slots.
    alice.server.send(rtnp::PlayerReady{.ready = true});
    bob.server.send(rtnp::PlayerReady{.ready = true});
    REQUIRE(runUntil(both, [&] { return alice.start && bob.start; }));
    CHECK(alice.start->yourSlot != bob.start->yourSlot);
    CHECK(alice.start->players.size() == 2);

    // Snapshots flow and both ships are visible to both players.
    REQUIRE(runUntil(both, [&] { return alice.myShip() && bob.myShip(); }));

    // Client prediction relies on a snapshot's position including every input
    // up to its last_input_seq: the first snapshot acking a single RIGHT tap
    // must already show the ship moved.
    float const restX = rtnp::fromPos(alice.myShip()->x);
    alice.tap = rtnp::Buttons::RIGHT;
    REQUIRE(runUntil(both, [&] { return alice.tapSeq && !alice.track.empty() && alice.track.back().first >= *alice.tapSeq; }));
    for (auto const &[ack, x] : alice.track) {
        if (ack >= *alice.tapSeq) {
            CHECK(x > restX);
            break;
        }
    }

    // Alice holds RIGHT + FIRE: her ship moves right and shots appear.
    float const startX = rtnp::fromPos(alice.myShip()->x);
    alice.buttons = rtnp::Buttons::RIGHT | rtnp::Buttons::FIRE;
    REQUIRE(runUntil(both, [&] {
        bool shot = false;
        for (auto const &[id, e] : bob.entities)
            shot = shot || e.type == rtnp::EntityType::PlayerShot;
        return shot && alice.myShip() && rtnp::fromPos(alice.myShip()->x) > startX + 50.f;
    }));
    // Shots leave the screen: removed by reliable ENTITY_DESTROY, never by absence.
    REQUIRE(runUntil(both, [&] { return !bob.destroyed.empty(); }));
    // First wave after 2 s.
    REQUIRE(runUntil(both, [&] { return alice.wave >= 1; }));

    // Bob quits mid-game: Alice is told, the game goes on.
    bob.server.disconnect();
    REQUIRE(runUntil({&alice}, [&] { return alice.playerLeftSeen; }));
    CHECK(alice.server.status() == rtype::ServerConnection::Status::Connected);
    CHECK(alice.server.state() == SessionState::InGame);

    alice.server.disconnect();
    rtype::Server::requestStop();
    serverThread.join();
}

CHECK_MAIN()
