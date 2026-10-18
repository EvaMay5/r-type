/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** MessageRegistry
*/

#ifndef MESSAGEREGISTRY_HPP_
#define MESSAGEREGISTRY_HPP_

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include "ByteReader.hpp"
#include "ByteWriter.hpp"
#include "EventBus.hpp"
#include "NetEvents.hpp"
#include "Protocol.hpp"

namespace rengine
{
    enum class Reliability {
        Unreliable, // may be lost or arrive out of order: frequent state, a newer one replaces it
        Reliable,   // resent until acknowledged, delivered once and in order
    };

    // The game's own network messages. Register each one once, with the same
    // id on the client and the server (typically in code shared by both):
    //
    //     struct ChatLine {
    //         std::string text;
    //         template <class Ar> bool serialize(Ar &ar) { return ar.string(text, 100); }
    //     };
    //     engine.getMessages().add<ChatLine>(32, rengine::Reliability::Reliable);
    //
    // Received messages are published as NetMessage<ChatLine> on the EventBus.
    class MessageRegistry
    {
    public:
        struct Info {
            std::uint8_t id = 0;
            Reliability reliability = Reliability::Reliable;
            std::string name;
        };

        template <class T>
        void add(std::uint8_t id, Reliability reliability)
        {
            static_assert(net::MemberSerializable<T, net::ByteReader> && net::MemberSerializable<T, net::ByteWriter>,
                "a network message needs: template <class Ar> bool serialize(Ar &ar)");
            static_assert(std::is_default_constructible_v<T>, "a network message must be default constructible");
            if (id < net::msg::FIRST_USER_ID)
                throw std::logic_error("MessageRegistry: ids below 32 are reserved by the engine");
            if (_handlers[id])
                throw std::logic_error("MessageRegistry: id " + std::to_string(id) + " is already used");
            if (_types.contains(typeid(T)))
                throw std::logic_error(std::string("MessageRegistry: type already registered: ") + typeid(T).name());
            _types.emplace(typeid(T), Info{id, reliability, typeid(T).name()});
            _handlers[id] = [](std::span<const std::uint8_t> payload, PeerId peer, EventBus &bus) {
                NetMessage<T> message{peer, T{}};
                if (!net::fromBytes(payload, message.data))
                    return false;
                bus.publish(message);
                return true;
            };
        }

        template <class T>
        Info const &info() const
        {
            auto it = _types.find(typeid(T));
            if (it == _types.end())
                throw std::logic_error(std::string("MessageRegistry: message not registered: ") + typeid(T).name());
            return it->second;
        }

        template <class T>
        std::vector<std::uint8_t> encode(T const &message) const
        {
            return net::toBytes(message);
        }

        bool isKnown(std::uint8_t id) const { return static_cast<bool>(_handlers[id]); }

        // Decodes and publishes a received message. False if the id is unknown
        // or the payload malformed (the caller counts it as a bad packet).
        bool dispatch(std::uint8_t id, std::span<const std::uint8_t> payload, PeerId peer, EventBus &bus) const
        {
            return _handlers[id] && _handlers[id](payload, peer, bus);
        }

    private:
        using Handler = std::function<bool(std::span<const std::uint8_t>, PeerId, EventBus &)>;
        std::array<Handler, 256> _handlers;
        std::unordered_map<std::type_index, Info> _types;
    };
}

#endif /* !MESSAGEREGISTRY_HPP_ */
