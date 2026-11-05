/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceId
*/

#ifndef RESOURCEID_HPP_
#define RESOURCEID_HPP_

#include <cstdint>
#include <functional>

namespace rengine {
    template <typename Tag>
    struct ResourceId
    {
        std::uint32_t value = 0;

        constexpr bool operator==(ResourceId const &) const = default;
    };

    using TextureId = ResourceId<struct TextureTag>;
    using SoundId = ResourceId<struct SoundTag>;
    using FontId = ResourceId<struct FontTag>;
}

template <typename Tag>
struct std::hash<rengine::ResourceId<Tag>>
{
    std::size_t operator()(rengine::ResourceId<Tag> const &id) const noexcept
    {
        return std::hash<std::uint32_t>{}(id.value);
    }
};

#endif /* !RESOURCEID_HPP_ */
