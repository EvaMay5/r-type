/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ConnectionTests
*/

#include <random>
#include "Check.hpp"
#include "Connection.hpp"
#include "Packet.hpp"

using namespace rtnp;
using namespace std::chrono_literals;
using TimePoint = Connection::TimePoint;

namespace
{
    // Two connections joined by a simulated link that can lose, duplicate
    // and reorder datagrams. Time only moves when step() is called.
    struct Link {
        TimePoint now{};
        Connection a{0xA11CE, now};
        Connection b{0xA11CE, now};
        std::mt19937 rng{42};
        double loss = 0.0;
        double duplicate = 0.0;
        bool reorder = false;
        std::vector<Message> receivedByB;
        std::vector<Message> receivedByA;

        void carry(Connection &from, Connection &to, std::vector<Message> &inbox)
        {
            auto datagrams = from.takeOutgoing();
            std::uniform_real_distribution<double> chance(0.0, 1.0);

            if (reorder)
                std::shuffle(datagrams.begin(), datagrams.end(), rng);
            for (auto const &bytes : datagrams) {
                int copies = chance(rng) < loss ? 0 : (chance(rng) < duplicate ? 2 : 1);
                for (int i = 0; i < copies; ++i) {
                    RawPacket raw;
                    if (readPacket(bytes, Direction::Both, raw) != PacketError::None)
                        continue;
                    auto message = decode(raw.info->opcode, raw.payload);
                    if (message)
                        to.receive(raw.header, std::move(*message), now);
                }
            }
            while (auto m = to.poll())
                inbox.push_back(std::move(*m));
        }

        void step(std::chrono::milliseconds dt = 16ms)
        {
            now += dt;
            a.update(now);
            b.update(now);
            carry(a, b, receivedByB);
            carry(b, a, receivedByA);
        }
    };

    std::vector<std::uint8_t> payloadsOfDestroys(std::vector<Message> const &messages)
    {
        std::vector<std::uint8_t> ids;
        for (auto const &m : messages) {
            if (auto const *d = std::get_if<EntityDestroy>(&m))
                ids.push_back(static_cast<std::uint8_t>(d->entities[0].entityId));
        }
        return ids;
    }

    EntityDestroy destroyOf(std::uint32_t id)
    {
        return EntityDestroy{.entities = {{id, DestroyReason::Killed}}};
    }
}

TEST("reliable messages arrive once and in order on a perfect link")
{
    Link link;

    for (std::uint32_t i = 0; i < 10; ++i)
        CHECK(link.a.send(destroyOf(i), link.now));
    link.step();
    link.step();
    auto ids = payloadsOfDestroys(link.receivedByB);
    REQUIRE(ids.size() == 10);
    for (std::uint8_t i = 0; i < 10; ++i)
        CHECK(ids[i] == i);
    // b's acks (riding on its ping/ack traffic) emptied a's window.
    for (int i = 0; i < 5; ++i)
        link.step();
    CHECK(link.a.reliableInFlight() == 0);
}

TEST("reliable messages survive 30% loss, duplicates and reordering")
{
    Link link;
    link.loss = 0.3;
    link.duplicate = 0.2;
    link.reorder = true;

    for (std::uint32_t i = 0; i < 200; ++i) {
        CHECK(link.a.send(destroyOf(i % 256), link.now));
        link.step();
    }
    for (int i = 0; i < 300; ++i)
        link.step();
    auto ids = payloadsOfDestroys(link.receivedByB);
    REQUIRE(ids.size() == 200);
    bool ordered = true;
    for (std::size_t i = 0; i < ids.size(); ++i)
        ordered = ordered && ids[i] == static_cast<std::uint8_t>(i);
    CHECK(ordered);
    CHECK(link.a.reliableInFlight() == 0);
    CHECK(!link.a.isTimedOut(link.now));
}

TEST("unreliable stale packets are dropped, newest wins")
{
    TimePoint now{};
    Connection c(1, now);
    Header h;
    h.sessionToken = 1;

    h.seq = 10;
    CHECK(c.receive(h, PlayerInput{.inputs = {{5, 0}}}, now));
    h.seq = 9; // older PLAYER_INPUT
    CHECK(!c.receive(h, PlayerInput{.inputs = {{4, 0}}}, now));
    h.seq = 10; // duplicate
    CHECK(!c.receive(h, PlayerInput{.inputs = {{5, 0}}}, now));
    h.seq = 8; // older, but a different opcode: fine
    CHECK(c.receive(h, Disconnect{}, now));
    int count = 0;
    while (c.poll())
        ++count;
    CHECK(count == 2);
}

TEST("reliable message too far ahead is dropped and not acknowledged")
{
    TimePoint now{};
    Connection c(1, now);
    Header h;
    h.flags = FLAG_RELIABLE;

    h.seq = 1;
    h.relSeq = 1 + Connection::RECEIVE_WINDOW + 1;
    CHECK(!c.receive(h, destroyOf(1), now));
    h.seq = 2;
    h.relSeq = 1 + Connection::RECEIVE_WINDOW; // the furthest accepted
    CHECK(c.receive(h, destroyOf(2), now));
    CHECK(!c.poll()); // buffered until rel_seq 1 arrives

    // The dropped seq 1 is not in the acks: only seq 2 is.
    c.update(now + 40ms);
    auto out = c.takeOutgoing();
    REQUIRE(!out.empty());
    RawPacket raw;
    REQUIRE(readPacket(out.back(), Direction::Both, raw) == PacketError::None);
    CHECK(raw.header.ack == 2);
    CHECK((raw.header.ackBits & 1u) == 0);
}

TEST("ack bits track the last 33 packets across wrap-around")
{
    TimePoint now{};
    Connection c(1, now);
    Header h;

    for (std::uint16_t s : {65534, 65535, 0, 1, 3}) {
        h.seq = s;
        c.receive(h, GameEvent{}, now); // different events are all unreliable-ok
    }
    c.update(now + 40ms);
    auto out = c.takeOutgoing();
    RawPacket raw;
    REQUIRE(!out.empty());
    REQUIRE(readPacket(out.back(), Direction::Both, raw) == PacketError::None);
    CHECK(raw.header.ack == 3);
    // bit i = packet 3-1-i: 2 missing, then 1, 0, 65535, 65534 received
    CHECK(raw.header.ackBits == 0b11110);
}

TEST("pending queue overflow is reported")
{
    TimePoint now{};
    Connection c(1, now);

    for (std::size_t i = 0; i < Connection::MAX_IN_FLIGHT + Connection::MAX_PENDING; ++i)
        REQUIRE(c.send(destroyOf(1), now));
    CHECK(c.reliableInFlight() == Connection::MAX_IN_FLIGHT);
    CHECK(!c.send(destroyOf(1), now));
    CHECK(c.hasOverflowed());
}

TEST("timeouts: silence and unacknowledged reliable message")
{
    Link link;
    link.step();
    CHECK(!link.a.isTimedOut(link.now));
    CHECK(link.a.isTimedOut(link.now + 10s));

    // b never acks: a gives up on its reliable message after 10 s.
    Link oneWay;
    oneWay.loss = 1.0;
    oneWay.a.send(destroyOf(1), oneWay.now);
    for (int i = 0; i < 600; ++i)
        oneWay.step();
    CHECK(oneWay.a.isTimedOut(oneWay.now + 1s));
}

TEST("ping / pong updates the RTT")
{
    Link link;
    // One ping per second, smoothed by 1/8: 30 s brings 100 ms down to ~2 ms.
    for (int i = 0; i < 1500; ++i)
        link.step(20ms);
    // Delivery is instant, so the measured RTT converges well below the 100 ms start.
    CHECK(link.a.rtt() < 50ms);
}

CHECK_MAIN()
