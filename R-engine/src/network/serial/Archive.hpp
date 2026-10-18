/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Archive
*/

#ifndef ARCHIVE_HPP_
#define ARCHIVE_HPP_

#include <concepts>
#include <type_traits>

namespace rengine::net
{
    // A type is serializable when it has
    //
    //     template <class Ar> bool serialize(Ar &ar) { return ar(a) && ar(b) && ar.string(name, 16); }
    //
    // The same function writes (ByteWriter) and reads (ByteReader), so the
    // two directions can never disagree. Reading returns false on any error.
    template <class T, class Ar>
    concept MemberSerializable = requires(T &value, Ar &ar) {
        { value.serialize(ar) } -> std::convertible_to<bool>;
    };

    template <class T>
    concept Arithmetic = std::is_arithmetic_v<T>;
}

#endif /* !ARCHIVE_HPP_ */
