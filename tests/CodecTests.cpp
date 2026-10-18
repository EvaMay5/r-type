/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** CodecTests
*/

#include <array>
#include "Check.hpp"
#include "Codec.hpp"
#include "FixedPoint.hpp"
#include "SeqMath.hpp"
#include "SipHash.hpp"

using namespace rtnp;

TEST("reader decodes big-endian integers")
{
    std::array<std::uint8_t, 15> const data = {0x12, 0x34, 0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xFF};
    Reader r(data);
    std::uint16_t a = 0;
    std::uint32_t b = 0;
    std::uint64_t c = 0;
    std::uint8_t d = 0;

    CHECK(r.u16(a) && a == 0x1234);
    CHECK(r.u32(b) && b == 0xDEADBEEF);
    CHECK(r.u64(c) && c == 0x0102030405060708ULL);
    CHECK(r.u8(d) && d == 0xFF);
    CHECK(r.done());
    CHECK(!r.u8(d));
}

TEST("reader never reads past the end")
{
    std::array<std::uint8_t, 3> const data = {1, 2, 3};
    Reader r(data);
    std::uint32_t v = 0;
    std::uint16_t w = 0;

    CHECK(!r.u32(v));
    CHECK(r.remaining() == 3); // a failed read does not move
    CHECK(r.u16(w) && w == 0x0102);
    CHECK(!r.u16(w));
    CHECK(!r.skip(2));
}

TEST("reader rejects bools other than 0 and 1")
{
    std::array<std::uint8_t, 3> const data = {0, 1, 2};
    Reader r(data);
    bool b = true;

    CHECK(r.boolean(b) && !b);
    CHECK(r.boolean(b) && b);
    CHECK(!r.boolean(b));
}

TEST("reader string rules")
{
    std::string s;
    std::array<std::uint8_t, 4> const ok = {3, 'a', 'b', 'c'};
    std::array<std::uint8_t, 1> const empty = {0};
    std::array<std::uint8_t, 3> const truncated = {5, 'a', 'b'};
    std::array<std::uint8_t, 3> const control = {2, 'a', 0x07};
    std::array<std::uint8_t, 3> const highBit = {2, 'a', 0x80};

    {
        Reader r(ok);
        CHECK(r.str(s, 16) && s == "abc" && r.done());
    }
    {
        Reader r(ok);
        CHECK(!r.str(s, 2)); // longer than allowed
    }
    CHECK(!Reader(empty).str(s, 16));
    CHECK(!Reader(truncated).str(s, 16));
    CHECK(!Reader(control).str(s, 16));
    CHECK(!Reader(highBit).str(s, 16));
}

TEST("writer and reader round-trip")
{
    std::vector<std::uint8_t> out;
    Writer w(out);

    w.u8(7);
    w.u16(0xBEEF);
    w.u32(0x01020304);
    w.u64(0x1122334455667788ULL);
    w.i16(-1234);
    w.boolean(true);
    w.str("Eva");
    CHECK(out.size() == 1 + 2 + 4 + 8 + 2 + 1 + 4);

    Reader r(out);
    std::uint8_t a = 0;
    std::uint16_t b = 0;
    std::uint32_t c = 0;
    std::uint64_t d = 0;
    std::int16_t e = 0;
    bool f = false;
    std::string g;
    CHECK(r.u8(a) && a == 7);
    CHECK(r.u16(b) && b == 0xBEEF);
    CHECK(r.u32(c) && c == 0x01020304);
    CHECK(r.u64(d) && d == 0x1122334455667788ULL);
    CHECK(r.i16(e) && e == -1234);
    CHECK(r.boolean(f) && f);
    CHECK(r.str(g, 16) && g == "Eva");
    CHECK(r.done());
}

TEST("seqNewer handles wrap-around")
{
    CHECK(seqNewer(2, 1));
    CHECK(!seqNewer(1, 2));
    CHECK(!seqNewer(5, 5));
    CHECK(seqNewer(0, 65535));
    CHECK(seqNewer(10, 65530));
    CHECK(!seqNewer(65530, 10));
    CHECK(seqDistance(65535, 1) == 2);
}

TEST("fixed point positions and velocities")
{
    CHECK(toPos(100.25f) == 401);
    CHECK(fromPos(401) == 100.25f);
    CHECK(toPos(-8191.75f) == -32767);
    CHECK(toPos(100000.f) == 32767); // clamped, never wraps
    CHECK(toVel(-2.5f) == -40);
    CHECK(fromVel(-40) == -2.5f);
}

TEST("SipHash-2-4 reference vectors")
{
    SipKey key{};
    std::array<std::uint8_t, 15> message{};

    for (std::size_t i = 0; i < key.size(); ++i)
        key[i] = static_cast<std::uint8_t>(i);
    for (std::size_t i = 0; i < message.size(); ++i)
        message[i] = static_cast<std::uint8_t>(i);
    CHECK(sipHash24(key, {}) == 0x726fdb47dd0e0e31ULL);
    CHECK(sipHash24(key, message) == 0xa129ca6149be45e5ULL);
}

CHECK_MAIN()
