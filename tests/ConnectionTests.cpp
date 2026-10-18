/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ConnectionTests
*/

#include <algorithm>
#include <random>
#include "Check.hpp"
#include "ByteReader.hpp"
#include "Connection.hpp"

using namespace rengine::net;
using namespace std::chrono_literals;

namespace
{
    // Two Connections over a simulated link: loss, duplication, reordering, latency.
    struct Link {
        struct InFlight {
            Connection::TimePoint arrival;
            bool toB;
            std::vector<std::uint8_t> data;
        };

        Connection a;
        Connection b;
        Connection::TimePoint now;
        std::mt19937 rng{42};
        double loss = 0;
        double duplicate = 0;
        Connection::Duration latency = 20ms;
        Connection::Duration jitter = 0ms;
        std::vector<InFlight> wire;

        explicit Link(Connection::TimePoint start) : a(1, start), b(1, start), now(start) {}

        bool chance(double p) { return std::uniform_real_distribution<>(0, 1)(rng) < p; }

        void transfer(Connection &from, bool toB)
        {
            for (auto &datagram : from.takeOutgoing()) {
                int const copies = chance(duplicate) ? 2 : 1;
                for (int i = 0; i < copies; ++i) {
                    if (chance(loss))
                        continue;
                    auto delay = latency;
                    if (jitter > 0ms)
                        delay += std::chrono::milliseconds(rng() % (jitter / 1ms));
                    wire.push_back({now + delay, toB, datagram});
                }
            }
        }

        void step(Connection::Duration dt = 16ms)
        {
            now += dt;
            a.update(now);
            b.update(now);
            transfer(a, true);
            transfer(b, false);
            std::stable_sort(wire.begin(), wire.end(), [](auto const &x, auto const &y) { return x.arrival < y.arrival; });
            while (!wire.empty() && wire.front().arrival <= now) {
                auto packet = std::move(wire.front());
                wire.erase(wire.begin());
                PacketHeader header;
                if (readHeader(packet.data, header) != HeaderStatus::Ok)
                    continue;
                auto payload = std::span<const std::uint8_t>(packet.data).subspan(HEADER_SIZE);
                (packet.toB ? b : a).receive(header, payload, now);
            }
        }
    };

    std::vector<std::uint32_t> drain(Connection &c, std::uint8_t id)
    {
        std::vector<std::uint32_t> values;
        while (auto m = c.poll()) {
            std::uint32_t value = 0;
            if (m->id == id && fromBytes(m->payload, value))
                values.push_back(value);
        }
        return values;
    }
}

TEST("reliable messages arrive once and in order despite loss, duplicates and reordering")
{
    Link link(Connection::Clock::now());
    link.loss = 0.3;
    link.duplicate = 0.2;
    link.jitter = 60ms;
    std::vector<std::uint32_t> received;
    std::uint32_t sent = 0;
    for (int tick = 0; tick < 2000; ++tick) {
        if (sent < 500 && tick % 2 == 0) {
            auto payload = toBytes(sent++);
            link.a.send(40, payload, true, link.now);
        }
        link.step();
        auto got = drain(link.b, 40);
        received.insert(received.end(), got.begin(), got.end());
    }
    CHECK(received.size() == 500);
    bool ordered = true;
    for (std::uint32_t i = 0; i < received.size(); ++i)
        ordered = ordered && received[i] == i;
    CHECK(ordered);
    CHECK(!link.a.hasFailed());
    CHECK(link.a.reliableInFlight() == 0);
    CHECK(link.a.stats().resent > 0);
}

TEST("unreliable messages are never duplicated")
{
    Link link(Connection::Clock::now());
    link.duplicate = 1.0;
    for (std::uint32_t i = 0; i < 100; ++i) {
        link.a.send(41, toBytes(i), false, link.now);
        link.step();
    }
    for (int i = 0; i < 10; ++i)
        link.step();
    CHECK(drain(link.b, 41).size() == 100);
}

TEST("acks ride on traffic and RTT is measured")
{
    Link link(Connection::Clock::now());
    link.latency = 50ms;
    for (int i = 0; i < 200; ++i) {
        link.a.send(40, toBytes(std::uint32_t(i)), true, link.now);
        link.step(10ms);
    }
    for (int i = 0; i < 50; ++i)
        link.step(10ms);
    CHECK(link.a.reliableInFlight() == 0);
    auto const rtt = std::chrono::duration_cast<std::chrono::milliseconds>(link.a.rtt()).count();
    CHECK(rtt >= 90 && rtt <= 130);
}

TEST("silence makes the connection time out")
{
    Link link(Connection::Clock::now());
    link.loss = 1.0;
    for (int i = 0; i < 400; ++i)
        link.step();
    CHECK(link.b.isTimedOut(link.now));
}

TEST("a reliable message never acknowledged fails the connection")
{
    Link link(Connection::Clock::now());
    link.loss = 1.0;
    link.a.send(40, toBytes(std::uint32_t(1)), true, link.now);
    for (int i = 0; i < 700; ++i)
        link.step();
    CHECK(link.a.hasFailed());
}

TEST("a reliable message far ahead is dropped and not acknowledged")
{
    auto const now = Connection::Clock::now();
    Connection c(1, now);
    PacketHeader header;
    header.flags = flags::RELIABLE;
    header.seq = 1;
    header.relSeq = 1 + Connection::RECEIVE_WINDOW;
    CHECK(!c.receive(header, {}, now));
    CHECK(!c.poll());
}

TEST("oversized payloads are refused")
{
    Connection c(1, Connection::Clock::now());
    std::vector<std::uint8_t> big(MAX_PAYLOAD_SIZE + 1);
    CHECK(!c.send(40, big, false, Connection::Clock::now()));
}

int main()
{
    return check::runAll();
}
