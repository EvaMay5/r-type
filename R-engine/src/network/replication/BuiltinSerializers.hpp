/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** BuiltinSerializers
*/

#ifndef BUILTINSERIALIZERS_HPP_
#define BUILTINSERIALIZERS_HPP_

#include "Life.hpp"
#include "NetComponents.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"

// Network encoding of the engine components that games usually replicate.
// A game component can define a member `serialize(Ar &)` instead.
namespace rengine
{
    // Position in 1/4 px (±8191 px), rotation in 1/64 degree, scale in 1/1024: 10 bytes.
    template <class Ar>
    bool netSerialize(Ar &ar, Transform &t)
    {
        float degrees = t.rotation.wrapSigned().asDegrees();
        bool const ok = ar.fixed16(t.position.x, 4.f) && ar.fixed16(t.position.y, 4.f) && ar.fixed16(degrees, 64.f)
            && ar.fixed16(t.scale.x, 1024.f) && ar.fixed16(t.scale.y, 1024.f);
        if constexpr (Ar::isReading)
            t.rotation = sf::degrees(degrees);
        return ok;
    }

    // 1/64 px per tick (±512 px per tick): 4 bytes.
    template <class Ar>
    bool netSerialize(Ar &ar, Velocity &v)
    {
        return ar.fixed16(v.x, 64.f) && ar.fixed16(v.y, 64.f);
    }

    template <class Ar>
    bool netSerialize(Ar &ar, Life &l)
    {
        std::int32_t current = l.currentLife;
        std::int32_t max = l.maxLife;
        bool const ok = ar(current) && ar(max);
        l.currentLife = current;
        l.maxLife = max;
        return ok;
    }

    template <class Ar>
    bool netSerialize(Ar &ar, NetOwner &o)
    {
        return ar(o.peer);
    }
}

#endif /* !BUILTINSERIALIZERS_HPP_ */
