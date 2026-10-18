/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** NetworkTests
*/

#include <random>
#include <thread>
#include "Check.hpp"
#include "Engine.hpp"
#include "Transform.hpp"
#include "UdpSocket.hpp"

using namespace std::chrono_literals;

// A real server and real clients on the loopback interface, each with its
// own headless Engine, ticked by hand.
namespace
{
    constexpr std::uint16_t PORT = 47811;
    constexpr std::uint32_t GAME = 1234;

    struct Chat {
        std::string text;
        template <class Ar> bool serialize(Ar &ar) { return ar.string(text, 100); }
    };

    rengine::EngineConfig config(std::uint32_t gameId = GAME)
    {
        return {.headless = true, .gameId = gameId};
    }

    void setup(rengine::Engine &engine)
    {
        engine.getMessages().add<Chat>(32, rengine::Reliability::Reliable);
        engine.getReplication().addComponent<rengine::Transform>(0);
    }

    // Ticks every engine's network until `done` or a timeout.
    template <class Done>
    bool pump(std::vector<rengine::Engine *> engines, Done done, std::chrono::milliseconds timeout = 3000ms)
    {
        auto const end = std::chrono::steady_clock::now() + timeout;
        while (std::chrono::steady_clock::now() < end) {
            for (auto *e : engines) {
                e->getNetServer().beginTick();
                e->getNetClient().beginTick();
            }
            for (auto *e : engines) {
                e->getNetServer().endTick();
                e->getNetClient().endTick();
            }
            if (done())
                return true;
            std::this_thread::sleep_for(2ms);
        }
        return false;
    }
}

TEST("handshake, replication, messages, disconnection")
{
    rengine::Engine server(config());
    rengine::Engine client(config());
    setup(server);
    setup(client);

    std::vector<rengine::PeerId> joined;
    std::vector<rengine::DisconnectReason> left;
    std::vector<std::string> chat;
    server.getEventBus().subscribe<rengine::PeerConnected>([&](auto const &e) {
        joined.push_back(e.peer);
        auto &r = server.getRegistry();
        auto entity = r.spawnEntity();
        r.addComponent(entity, rengine::Replicated{7});
        r.addComponent(entity, rengine::NetOwner{e.peer});
        r.addComponent(entity, rengine::Transform(10, 20));
    });
    server.getEventBus().subscribe<rengine::PeerDisconnected>([&](auto const &e) { left.push_back(e.reason); });
    server.getEventBus().subscribe<rengine::NetMessage<Chat>>([&](auto const &m) { chat.push_back(m.data.text); });
    bool archetypeBuilt = false;
    client.getReplication().addArchetype(7, [&](rengine::Engine &, rengine::entity_t) { archetypeBuilt = true; });

    CHECK(server.getNetServer().listen(PORT));
    CHECK(client.getNetClient().connect("127.0.0.1", std::to_string(PORT), "tester"));
    CHECK(pump({&server, &client}, [&] { return client.getNetClient().isConnected() && !joined.empty(); }));
    CHECK(client.getNetClient().self() == joined.at(0));
    CHECK(server.getNetServer().peerName(joined.at(0)) == "tester");

    auto &mirror = client.getNetClient().replication();
    CHECK(pump({&server, &client}, [&] { return mirror.entityCount() == 1; }));
    CHECK(archetypeBuilt);

    // The server moves the entity: the next snapshot brings the new position.
    auto &serverTransforms = server.getRegistry().getComponents<rengine::Transform>();
    for (auto &t : serverTransforms)
        if (t)
            t->position = {100.25f, 50.5f};
    auto const &transforms = client.getRegistry().getComponents<rengine::Transform>();
    auto const &owners = client.getRegistry().getComponents<rengine::NetOwner>();
    CHECK(pump({&server, &client}, [&] {
        for (std::size_t i = 0; i < transforms.size(); ++i)
            if (transforms[i] && transforms[i]->position == sf::Vector2f{100.25f, 50.5f})
                return i < owners.size() && owners[i] && owners[i]->peer == client.getNetClient().self();
        return false;
    }));

    client.getNetClient().send(Chat{"hello"});
    CHECK(pump({&server, &client}, [&] { return !chat.empty(); }));
    CHECK(chat.at(0) == "hello");

    client.getNetClient().disconnect();
    CHECK(pump({&server, &client}, [&] { return !left.empty(); }));
    CHECK(left.at(0) == rengine::DisconnectReason::Quit);
    CHECK(server.getNetServer().peers().empty());
}

TEST("a client of another game is rejected")
{
    rengine::Engine server(config());
    rengine::Engine client(config(GAME + 1));
    std::optional<rengine::DisconnectReason> reason;
    client.getEventBus().subscribe<rengine::DisconnectedFromServer>([&](auto const &e) { reason = e.reason; });

    CHECK(server.getNetServer().listen(PORT));
    CHECK(client.getNetClient().connect("127.0.0.1", std::to_string(PORT)));
    CHECK(pump({&server, &client}, [&] { return reason.has_value(); }));
    CHECK(reason == rengine::DisconnectReason::WrongGame);
}

TEST("the server is full")
{
    rengine::Engine server(config());
    rengine::Engine first(config());
    rengine::Engine second(config());
    std::optional<rengine::DisconnectReason> reason;
    second.getEventBus().subscribe<rengine::DisconnectedFromServer>([&](auto const &e) { reason = e.reason; });

    CHECK(server.getNetServer().listen(PORT, 1));
    CHECK(first.getNetClient().connect("127.0.0.1", std::to_string(PORT)));
    CHECK(pump({&server, &first}, [&] { return first.getNetClient().isConnected(); }));
    CHECK(second.getNetClient().connect("127.0.0.1", std::to_string(PORT)));
    CHECK(pump({&server, &first, &second}, [&] { return reason.has_value(); }));
    CHECK(reason == rengine::DisconnectReason::ServerFull);
}

TEST("garbage datagrams do not disturb the server")
{
    rengine::Engine server(config());
    rengine::Engine client(config());
    setup(server);
    setup(client);
    CHECK(server.getNetServer().listen(PORT));

    rengine::net::UdpSocket attacker;
    CHECK(attacker.open());
    auto const target = rengine::net::UdpSocket::resolve("127.0.0.1", std::to_string(PORT));
    std::mt19937 rng(7);
    for (int i = 0; i < 3000; ++i) {
        std::vector<std::uint8_t> data(1 + rng() % 1400);
        for (auto &b : data)
            b = static_cast<std::uint8_t>(rng());
        // Some with a valid magic and version, to go further in the pipeline.
        if (i % 2 == 0 && data.size() > 3) {
            data[0] = 0x52;
            data[1] = 0x45;
            data[2] = 1;
        }
        attacker.send(*target, std::move(data));
    }
    std::this_thread::sleep_for(100ms);
    CHECK(client.getNetClient().connect("127.0.0.1", std::to_string(PORT), "after"));
    CHECK(pump({&server, &client}, [&] { return client.getNetClient().isConnected(); }));
    CHECK(server.getNetServer().peers().size() == 1);
}

TEST("a crashed client times out and the server keeps running")
{
    rengine::Engine server(config());
    std::optional<rengine::DisconnectReason> reason;
    server.getEventBus().subscribe<rengine::PeerDisconnected>([&](auto const &e) { reason = e.reason; });
    CHECK(server.getNetServer().listen(PORT));
    {
        rengine::Engine client(config());
        CHECK(client.getNetClient().connect("127.0.0.1", std::to_string(PORT)));
        CHECK(pump({&server, &client}, [&] { return client.getNetClient().isConnected(); }));
        // From now on the client never ticks again: like a crash or a cable pulled.
        CHECK(pump({&server}, [&] { return reason.has_value(); }, 7000ms));
        CHECK(reason == rengine::DisconnectReason::Timeout);
    }
}

int main()
{
    return check::runAll();
}
