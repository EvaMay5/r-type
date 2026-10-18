/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** MessageTests
*/

#include <random>
#include "Check.hpp"
#include "Messages.hpp"
#include "OpcodeTable.hpp"
#include "Packet.hpp"

using namespace rtnp;

namespace
{
    std::vector<std::uint8_t> payloadOf(Message const &m)
    {
        std::vector<std::uint8_t> out;
        encode(m, out);
        return out;
    }

    // Encodes, checks the size against the opcode table, decodes again.
    template <typename T>
    std::optional<T> roundTrip(T const &message)
    {
        auto const payload = payloadOf(message);
        if (!opcodeInfo(T::OPCODE).payloadSizeOk(payload.size()))
            return std::nullopt;
        auto decoded = decode(T::OPCODE, payload);
        if (!decoded || !std::holds_alternative<T>(*decoded))
            return std::nullopt;
        return std::get<T>(*decoded);
    }

    bool malformed(Opcode opcode, std::vector<std::uint8_t> const &payload)
    {
        return !decode(opcode, payload).has_value();
    }
}

TEST("section 9.2 example packet, byte by byte")
{
    std::vector<std::uint8_t> const expected = {
        0x52, 0x54, 0x01, 0x20, 0x00, 0x0B, 0x00, 0x00,
        0x1A, 0x2B, 0x3C, 0x4D, 0x01, 0x05, 0x00, 0x40,
        0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00,
        0x02, 0x00, 0x00, 0x02, 0x01, 0x11, 0x00, 0x00, 0x02, 0x00, 0x01,
    };
    Header header;
    header.sessionToken = 0x1A2B3C4D;
    header.seq = 261;
    header.ack = 64;
    header.ackBits = 0xFFFFFFFF;
    PlayerInput input{.inputs = {{513, Buttons::UP | Buttons::FIRE}, {512, Buttons::UP}}};

    auto const bytes = encodePacket(header, input);
    CHECK(bytes == expected);

    RawPacket raw;
    REQUIRE(readPacket(expected, Direction::ToServer, raw) == PacketError::None);
    CHECK(raw.header.sessionToken == 0x1A2B3C4D);
    CHECK(raw.header.seq == 261);
    auto decoded = decode(Opcode::PlayerInput, raw.payload);
    REQUIRE(decoded && std::holds_alternative<PlayerInput>(*decoded));
    auto const &inputs = std::get<PlayerInput>(*decoded).inputs;
    REQUIRE(inputs.size() == 2);
    CHECK(inputs[0].inputSeq == 513 && inputs[0].buttons == (Buttons::UP | Buttons::FIRE));
    CHECK(inputs[1].inputSeq == 512 && inputs[1].buttons == Buttons::UP);
}

TEST("header validation")
{
    auto good = encodeStandalone(Ack{}, 42);
    RawPacket raw;

    CHECK(readPacket(good, Direction::ToServer, raw) == PacketError::None);

    auto badMagic = good;
    badMagic[0] = 0;
    CHECK(readPacket(badMagic, Direction::ToServer, raw) == PacketError::BadHeader);

    auto badVersion = good;
    badVersion[2] = 2;
    CHECK(readPacket(badVersion, Direction::ToServer, raw) == PacketError::VersionMismatch);

    auto badFlags = good;
    badFlags[6] = 0x02;
    CHECK(readPacket(badFlags, Direction::ToServer, raw) == PacketError::BadHeader);

    auto badReserved = good;
    badReserved[7] = 1;
    CHECK(readPacket(badReserved, Direction::ToServer, raw) == PacketError::BadHeader);

    auto trailing = good;
    trailing.push_back(0);
    CHECK(readPacket(trailing, Direction::ToServer, raw) == PacketError::BadHeader);

    auto unknownOpcode = good;
    unknownOpcode[3] = 0x00;
    CHECK(readPacket(unknownOpcode, Direction::ToServer, raw) == PacketError::UnknownOpcode);

    std::vector<std::uint8_t> tooShort(good.begin(), good.begin() + 21);
    CHECK(readPacket(tooShort, Direction::ToServer, raw) == PacketError::BadSize);

    std::vector<std::uint8_t> tooLong(MAX_DATAGRAM_SIZE + 1, 0);
    CHECK(readPacket(tooLong, Direction::ToServer, raw) == PacketError::BadSize);

    // A server must drop S->C opcodes.
    auto snapshot = encodeStandalone(WorldSnapshot{});
    CHECK(readPacket(snapshot, Direction::ToServer, raw) == PacketError::WrongDirection);
    CHECK(readPacket(snapshot, Direction::ToClient, raw) == PacketError::None);

    // RELIABLE flag must match the opcode.
    auto unreliableJoin = encodeStandalone(RoomJoin{.roomId = 1});
    unreliableJoin[6] = 0;
    CHECK(readPacket(unreliableJoin, Direction::ToServer, raw) == PacketError::BadReliableFlag);
}

TEST("handshake messages are padded to their fixed size")
{
    auto request = roundTrip(ConnectRequest{.clientNonce = 0x1122334455667788ULL});
    REQUIRE(request);
    CHECK(request->clientNonce == 0x1122334455667788ULL);
    CHECK(payloadOf(ConnectRequest{}).size() == 64);

    auto response = roundTrip(ConnectResponse{.clientNonce = 1, .cookie = 2, .name = "Player-One"});
    REQUIRE(response);
    CHECK(response->name == "Player-One" && response->cookie == 2);
    CHECK(payloadOf(ConnectResponse{.name = "A"}).size() == 64);
    CHECK(payloadOf(ConnectResponse{.name = "0123456789ABCDEF"}).size() == 64);

    auto accept = roundTrip(ConnectAccept{.clientNonce = 9, .sessionToken = 77, .clientId = 3});
    REQUIRE(accept);
    CHECK(accept->sessionToken == 77 && accept->clientId == 3 && accept->tickRate == 60 && accept->snapshotRate == 30);
    CHECK(payloadOf(ConnectChallenge{}).size() == 16);
    CHECK(payloadOf(ConnectReject{}).size() == 9);
}

TEST("lobby messages round-trip at their maximum size")
{
    RoomList list;
    for (std::uint16_t i = 1; i <= 16; ++i)
        list.rooms.push_back({i, std::string(24, 'r'), 4, 4, RoomStatus::InGame});
    CHECK(payloadOf(list).size() == 481);
    auto decodedList = roundTrip(list);
    REQUIRE(decodedList);
    CHECK(decodedList->rooms.size() == 16 && decodedList->rooms[15].roomId == 16);
    CHECK(roundTrip(RoomList{}).has_value()); // empty list = 1 byte

    RoomState state{.roomId = 3, .ownerClientId = 1, .maxPlayers = 4};
    for (std::uint8_t i = 0; i < 4; ++i)
        state.members.push_back({static_cast<std::uint16_t>(i + 1), i, i % 2 == 0, std::string(16, 'p')});
    CHECK(payloadOf(state).size() == 90);
    auto decodedState = roundTrip(state);
    REQUIRE(decodedState);
    CHECK(decodedState->members[2].ready && !decodedState->members[3].ready);

    GameStart start{.levelId = 1, .rngSeed = 0xCAFEBABE, .yourSlot = 2};
    for (std::uint8_t i = 0; i < 4; ++i)
        start.players.push_back({i, 100u + i});
    CHECK(payloadOf(start).size() == 27);
    auto decodedStart = roundTrip(start);
    REQUIRE(decodedStart);
    CHECK(decodedStart->rngSeed == 0xCAFEBABE && decodedStart->players[3].shipEntityId == 103);

    CHECK(roundTrip(RoomCreate{.name = "My room", .maxPlayers = 2})->name == "My room");
}

TEST("in-game messages round-trip at their maximum size")
{
    WorldSnapshot snapshot{.serverTick = 1000, .lastInputSeq = 990, .part = 1, .partCount = 2};
    for (std::uint32_t i = 0; i < 72; ++i)
        snapshot.entities.push_back({i, EntityType::Flyer, 3, EntityFlags::HIT_FLASH, 2, -40, 4000, -64, 16});
    CHECK(payloadOf(snapshot).size() == 1164);
    auto decodedSnapshot = roundTrip(snapshot);
    REQUIRE(decodedSnapshot);
    CHECK(decodedSnapshot->entities[71].entityId == 71 && decodedSnapshot->entities[0].x == -40);

    EntityDestroy destroy;
    for (std::uint32_t i = 0; i < 200; ++i)
        destroy.entities.push_back({i, DestroyReason::Killed});
    CHECK(payloadOf(destroy).size() == 1001);
    CHECK(roundTrip(destroy).has_value());

    GameOver over{.result = GameResult::Victory, .scores = {{0, 10}, {1, 20}, {2, 30}, {3, 40}}};
    CHECK(payloadOf(over).size() == 22);
    CHECK(roundTrip(over)->scores[3].score == 40);

    PlayerInput input;
    for (std::uint32_t i = 0; i < 8; ++i)
        input.inputs.push_back({100 - i, Buttons::RIGHT});
    CHECK(payloadOf(input).size() == 41);
    CHECK(roundTrip(input).has_value());

    CHECK(roundTrip(PlayerStatus{.slot = 3, .state = PlayerState::Out, .lives = 0, .score = 12345})->score == 12345);
    CHECK(roundTrip(GameEvent{.event = GameEventType::BossIncoming, .param = 7})->param == 7);
}

TEST("malformed payloads are rejected")
{
    // Trailing bytes
    CHECK(malformed(Opcode::RoomJoin, {0x00, 0x01, 0x00}));
    // room_id 0
    CHECK(malformed(Opcode::RoomJoin, {0x00, 0x00}));
    // bool out of range
    CHECK(malformed(Opcode::PlayerReady, {2}));
    // input count 0 and count larger than the bytes
    CHECK(malformed(Opcode::PlayerInput, {0, 0, 0, 0, 1, 0}));
    CHECK(malformed(Opcode::PlayerInput, {2, 0, 0, 0, 1, 0}));
    // input_seq not decreasing by 1
    CHECK(malformed(Opcode::PlayerInput, {2, 0, 0, 0, 5, 0, 0, 0, 0, 3, 0}));
    // snapshot: count does not match the bytes, part >= part_count
    std::vector<std::uint8_t> snap = payloadOf(WorldSnapshot{.partCount = 1});
    snap[11] = 1; // entity_count = 1 but no record follows
    CHECK(malformed(Opcode::WorldSnapshot, snap));
    std::vector<std::uint8_t> badPart = payloadOf(WorldSnapshot{.part = 0, .partCount = 1});
    badPart[8] = 1;
    CHECK(malformed(Opcode::WorldSnapshot, badPart));
    // destroy reason out of range
    CHECK(malformed(Opcode::EntityDestroy, {1, 0, 0, 0, 1, 3}));
    // room name with a control character
    CHECK(malformed(Opcode::RoomCreate, {2, 'a', '\n', 4}));
    // a forged count of 255 never allocates or reads past the end
    CHECK(malformed(Opcode::RoomList, {255}));
    CHECK(malformed(Opcode::EntityDestroy, {255, 0, 0, 0, 1, 0}));
    // payload size outside the opcode's bounds
    CHECK(malformed(Opcode::Ping, {0, 0, 0, 0}));
    CHECK(malformed(Opcode::ConnectRequest, std::vector<std::uint8_t>(63, 0)));
}

TEST("unknown codes are kept, never rejected")
{
    auto error = decode(Opcode::Error, std::vector<std::uint8_t>{200, 0x13});
    REQUIRE(error);
    CHECK(static_cast<int>(std::get<Error>(*error).code) == 200);
    CHECK(std::string(reasonToString(std::get<Error>(*error).code)) == "unknown error");

    auto event = decode(Opcode::GameEvent, std::vector<std::uint8_t>{99, 0, 0, 0, 0});
    CHECK(event.has_value());
}

TEST("fuzz: random datagrams never crash the decoder")
{
    std::mt19937 rng(1234);
    std::uniform_int_distribution<int> byte(0, 255);
    std::uniform_int_distribution<std::size_t> length(0, 1300);
    std::size_t accepted = 0;

    for (int i = 0; i < 200000; ++i) {
        std::vector<std::uint8_t> datagram(length(rng));
        for (auto &b : datagram)
            b = static_cast<std::uint8_t>(byte(rng));
        // Make a valid header half the time so payload parsers get exercised.
        if (i % 2 == 0 && datagram.size() >= HEADER_SIZE) {
            datagram[0] = 0x52;
            datagram[1] = 0x54;
            datagram[2] = VERSION;
            std::uint16_t const size = static_cast<std::uint16_t>(datagram.size() - HEADER_SIZE);
            datagram[4] = static_cast<std::uint8_t>(size >> 8);
            datagram[5] = static_cast<std::uint8_t>(size);
            datagram[6] &= FLAG_RELIABLE;
            datagram[7] = 0;
        }
        for (Direction d : {Direction::ToServer, Direction::ToClient}) {
            RawPacket raw;
            if (readPacket(datagram, d, raw) == PacketError::None && decode(raw.info->opcode, raw.payload))
                ++accepted;
        }
        // Every opcode's parser, on raw random bytes.
        auto const opcode = static_cast<Opcode>(byte(rng) & 0x2F);
        decode(opcode, std::span(datagram).first(std::min<std::size_t>(datagram.size(), 1200)));
    }
    CHECK(accepted > 0); // some random packets are valid (ACK, PING, ...)
}

TEST("fuzz: every truncation of a valid packet is rejected")
{
    WorldSnapshot snapshot{.serverTick = 5, .partCount = 1};
    for (std::uint32_t i = 0; i < 10; ++i)
        snapshot.entities.push_back({i, EntityType::PlayerShot, 0, 0, 1, 1, 2, 3, 4});
    std::vector<Message> const samples = {
        snapshot,
        RoomState{.roomId = 1, .ownerClientId = 1, .maxPlayers = 4, .members = {{1, 0, true, "Eva"}, {2, 1, false, "Bob"}}},
        ConnectResponse{.clientNonce = 1, .cookie = 2, .name = "Eva"},
        GameStart{.levelId = 1, .players = {{0, 1}, {1, 2}}},
    };

    for (auto const &message : samples) {
        auto const payload = payloadOf(message);
        for (std::size_t n = 0; n < payload.size(); ++n)
            CHECK(malformed(opcodeOf(message), std::vector<std::uint8_t>(payload.begin(), payload.begin() + n)));
    }
}

CHECK_MAIN()
