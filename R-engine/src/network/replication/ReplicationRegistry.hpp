/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ReplicationRegistry
*/

#ifndef REPLICATIONREGISTRY_HPP_
#define REPLICATIONREGISTRY_HPP_

#include <algorithm>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include "BuiltinSerializers.hpp"
#include "ByteReader.hpp"
#include "ByteWriter.hpp"
#include "NetComponents.hpp"
#include "Registry.hpp"

namespace rengine
{
    class Engine;

    template <class C, class Ar>
    concept FreeNetSerializable = requires(C &c, Ar &ar) {
        { netSerialize(ar, c) } -> std::convertible_to<bool>;
    };

    // What the game replicates, declared once in code shared by client and
    // server (same ids on both sides):
    //
    //     auto &rep = engine.getReplication();
    //     rep.addComponent<rengine::Transform>(0);
    //     rep.addComponent<Score>(1);                  // has serialize(Ar &)
    //     rep.addArchetype(SHIP, [](Engine &e, entity_t ship) { ... add Sprite, Animation ... });
    //
    // Archetype setups only run on clients, after the replicated components
    // were applied: they add what only matters for display.
    class ReplicationRegistry
    {
    public:
        using ArchetypeSetup = std::function<void(Engine &, entity_t)>;

        static constexpr std::size_t MAX_COMPONENT_SIZE = 255;

        template <class C>
        void addComponent(ComponentId id)
        {
            static_assert(std::is_default_constructible_v<C>, "a replicated component must be default constructible");
            static_assert(net::MemberSerializable<C, net::ByteWriter> || FreeNetSerializable<C, net::ByteWriter>,
                "a replicated component needs serialize(Ar &) or a netSerialize(Ar &, C &) overload");
            for (auto const &codec : _codecs)
                if (codec.id == id || codec.type == typeid(C))
                    throw std::logic_error("ReplicationRegistry: component id or type registered twice");
            _codecs.push_back(Codec{id, typeid(C),
                [](Registry &r, std::size_t index, std::vector<std::uint8_t> &out) {
                    auto &components = r.getComponents<C>();
                    if (index >= components.size() || !components[index])
                        return false;
                    net::ByteWriter writer(out);
                    return serializeComponent(writer, *components[index]);
                },
                [](Registry &r, entity_t entity, std::span<const std::uint8_t> data) {
                    auto &components = r.getComponents<C>();
                    C value = entity < components.size() && components[entity] ? *components[entity] : C{};
                    net::ByteReader reader(data);
                    if (!serializeComponent(reader, value) || !reader.finished())
                        return false;
                    r.addComponent(entity, std::move(value));
                    return true;
                }});
            std::sort(_codecs.begin(), _codecs.end(), [](Codec const &a, Codec const &b) { return a.id < b.id; });
        }

        void addArchetype(ArchetypeId id, ArchetypeSetup setup) { _archetypes[id] = std::move(setup); }

        ArchetypeSetup const *archetype(ArchetypeId id) const
        {
            auto it = _archetypes.find(id);
            return it == _archetypes.end() ? nullptr : &it->second;
        }

        // Entity components on the wire: u8 count, then for each component
        // u8 id, u8 length, bytes. The length lets a receiver skip ids it
        // does not know, and bounds every component read.
        void writeComponents(Registry &r, std::size_t index, net::ByteWriter &writer) const
        {
            std::vector<std::vector<std::uint8_t>> parts;
            std::vector<ComponentId> ids;
            for (auto const &codec : _codecs) {
                std::vector<std::uint8_t> data;
                if (codec.write(r, index, data) && data.size() <= MAX_COMPONENT_SIZE) {
                    ids.push_back(codec.id);
                    parts.push_back(std::move(data));
                }
            }
            writer(static_cast<std::uint8_t>(parts.size()));
            for (std::size_t i = 0; i < parts.size(); ++i) {
                writer(ids[i]);
                writer(static_cast<std::uint8_t>(parts[i].size()));
                writer.bytes(parts[i]);
            }
        }

        // Reads what writeComponents wrote and applies it to `entity`.
        // `entity == nullptr` only validates and skips the bytes.
        bool readComponents(Registry &r, entity_t const *entity, net::ByteReader &reader) const
        {
            std::uint8_t count = 0;
            if (!reader(count))
                return false;
            for (std::uint8_t i = 0; i < count; ++i) {
                ComponentId id = 0;
                std::uint8_t length = 0;
                std::span<const std::uint8_t> data;
                if (!reader(id) || !reader(length) || !reader.bytes(length, data))
                    return false;
                auto it = std::find_if(_codecs.begin(), _codecs.end(), [id](Codec const &c) { return c.id == id; });
                if (it == _codecs.end() || !entity)
                    continue;
                if (!it->read(r, *entity, data))
                    return reader.fail();
            }
            return true;
        }

    private:
        struct Codec {
            ComponentId id;
            std::type_index type;
            std::function<bool(Registry &, std::size_t, std::vector<std::uint8_t> &)> write;
            std::function<bool(Registry &, entity_t, std::span<const std::uint8_t>)> read;
        };

        std::vector<Codec> _codecs;
        std::unordered_map<ArchetypeId, ArchetypeSetup> _archetypes;

        template <class Ar, class C>
        static bool serializeComponent(Ar &ar, C &component)
        {
            if constexpr (net::MemberSerializable<C, Ar>)
                return component.serialize(ar);
            else
                return netSerialize(ar, component);
        }
    };
}

#endif /* !REPLICATIONREGISTRY_HPP_ */
