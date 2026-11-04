/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** entity
*/

#ifndef ENTITY_HPP_
#define ENTITY_HPP_

#include <cstddef>

namespace rengine {
    class Entity
    {
    public:
        operator std::size_t() const { return _id; }

    private:
        friend class Registry;
        explicit Entity(std::size_t id) :
            _id(id)
        {}
        std::size_t _id;
    };

    using entity_t = Entity;
}

#endif /* !ENTITY_HPP_ */
