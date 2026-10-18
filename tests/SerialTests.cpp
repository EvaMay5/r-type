/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SerialTests
*/

#include <random>
#include "Check.hpp"
#include "ByteReader.hpp"
#include "ByteWriter.hpp"
#include "EngineMessages.hpp"
#include "Header.hpp"
#include "SeqMath.hpp"

using namespace rengine::net;

namespace
{
    enum class Color : std::uint8_t { Red, Green };

    struct Sample {
        std::uint8_t a = 0;
        std::int16_t b = 0;
        std::uint32_t c = 0;
        std::uint64_t d = 0;
        bool flag = false;
        float f = 0;
        Color color = Color::Red;
        std::string name;
        std::vector<std::uint16_t> values;
        float fixed = 0;

        template <class Ar>
        bool serialize(Ar &ar)
        {
            return ar(a) && ar(b) && ar(c) && ar(d) && ar(flag) && ar(f) && ar(color) && ar.string(name, 16)
                && ar.vector(values, 10) && ar.fixed16(fixed, 4.f);
        }
    };

    Sample makeSample()
    {
        return Sample{0xAB, -1234, 0xDEADBEEF, 0x0102030405060708ULL, true, 3.5f, Color::Green, "Alice",
            {1, 2, 65535}, 123.25f};
    }
}

TEST("round trip of every supported type")
{
    auto bytes = toBytes(makeSample());
    Sample out;
    CHECK(fromBytes(bytes, out));
    CHECK(out.a == 0xAB && out.b == -1234 && out.c == 0xDEADBEEF && out.d == 0x0102030405060708ULL);
    CHECK(out.flag && out.f == 3.5f && out.color == Color::Green && out.name == "Alice");
    CHECK((out.values == std::vector<std::uint16_t>{1, 2, 65535}));
    CHECK(out.fixed == 123.25f);
}

TEST("integers are big-endian")
{
    auto bytes = toBytes(std::uint32_t{0x01020304});
    CHECK((bytes == std::vector<std::uint8_t>{1, 2, 3, 4}));
}

TEST("every truncation fails without reading past the end")
{
    auto bytes = toBytes(makeSample());
    for (std::size_t size = 0; size < bytes.size(); ++size) {
        Sample out;
        CHECK(!fromBytes(std::span(bytes).first(size), out));
    }
}

TEST("trailing bytes are rejected")
{
    auto bytes = toBytes(makeSample());
    bytes.push_back(0);
    Sample out;
    CHECK(!fromBytes(bytes, out));
}

TEST("invalid bool, long string, non printable, forged count")
{
    auto bytes = toBytes(makeSample());
    // Offsets: a(1) b(2) c(4) d(8) -> flag at 15.
    auto badBool = bytes;
    badBool[15] = 2;
    Sample out;
    CHECK(!fromBytes(badBool, out));

    Sample longName = makeSample();
    longName.name = std::string(20, 'x');
    auto written = toBytes(longName); // the writer cuts to 16
    CHECK(fromBytes(written, out) && out.name.size() == 16);
    auto forgedLength = written;
    forgedLength[21] = 20; // string length byte, after flag(1) f(4) color(1)
    CHECK(!fromBytes(forgedLength, out));

    auto control = toBytes(makeSample());
    control[22] = '\n';
    CHECK(!fromBytes(control, out));

    std::vector<std::uint8_t> hugeCount = {0xFF, 0xFF};
    std::vector<std::uint16_t> values;
    ByteReader reader(hugeCount);
    CHECK(!reader.vector(values, 65535));
    CHECK(values.empty());
}

TEST("fixed point rounds and clamps")
{
    float value = 100000.f;
    auto bytes = toBytes(std::int16_t{0});
    std::vector<std::uint8_t> out;
    ByteWriter writer(out);
    writer.fixed16(value, 4.f);
    ByteReader reader(out);
    float back = 0;
    CHECK(reader.fixed16(back, 4.f) && back == 32767.f / 4.f);
}

TEST("header validation")
{
    PacketHeader header;
    header.msgId = 42;
    header.flags = flags::RELIABLE;
    header.token = 7;
    header.seq = 65535;
    std::vector<std::uint8_t> datagram;
    writeHeader(datagram, header);
    CHECK(datagram.size() == HEADER_SIZE);
    PacketHeader back;
    CHECK(readHeader(datagram, back) == HeaderStatus::Ok);
    CHECK(back.msgId == 42 && back.token == 7 && back.seq == 65535 && back.isReliable());

    CHECK(readHeader(std::span(datagram).first(HEADER_SIZE - 1), back) == HeaderStatus::BadSize);
    auto badMagic = datagram;
    badMagic[0] = 0;
    CHECK(readHeader(badMagic, back) == HeaderStatus::BadMagic);
    auto badVersion = datagram;
    badVersion[2] = 99;
    CHECK(readHeader(badVersion, back) == HeaderStatus::BadVersion);
    auto badFlags = datagram;
    badFlags[4] = 0x80;
    CHECK(readHeader(badFlags, back) == HeaderStatus::BadFlags);
    std::vector<std::uint8_t> tooBig(MAX_DATAGRAM_SIZE + 1, 0);
    CHECK(readHeader(tooBig, back) == HeaderStatus::BadSize);
}

TEST("the CONNECT_REQUEST example of docs/protocol.md section 10")
{
    std::vector<std::uint8_t> datagram;
    PacketHeader header;
    header.msgId = msg::ConnectRequest;
    writeHeader(datagram, header);
    ByteWriter writer(datagram);
    writer(ConnectRequest{0x52545950, 0x0102030405060708ULL, "Bob"});
    std::vector<std::uint8_t> const expected = {
        0x52, 0x45, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x52, 0x54, 0x59, 0x50, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x03, 0x42, 0x6F, 0x62};
    CHECK(datagram == expected);
}

TEST("sequence numbers wrap around")
{
    CHECK(seqNewer(1, 0));
    CHECK(seqNewer(0, 65535));
    CHECK(!seqNewer(65535, 0));
    CHECK(!seqNewer(5, 5));
    CHECK(seqDistance(2, 65534) == 4);
}

TEST("fuzzing: 200000 random buffers never crash")
{
    std::mt19937 rng(1234);
    std::size_t decoded = 0;
    for (int i = 0; i < 200000; ++i) {
        std::vector<std::uint8_t> data(rng() % 64);
        for (auto &byte : data)
            byte = static_cast<std::uint8_t>(rng());
        Sample sample;
        InputMessage input;
        ConnectRequest request;
        decoded += fromBytes(data, sample) + fromBytes(data, input) + fromBytes(data, request);
        PacketHeader header;
        readHeader(data, header);
    }
    CHECK(decoded < 200000 * 3);
}

int main()
{
    return check::runAll();
}
