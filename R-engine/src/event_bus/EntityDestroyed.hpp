/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EntityDestroyed
*/

#ifndef ENTITYDESTROYED_HPP_
#define ENTITYDESTROYED_HPP_

#include "Entity.hpp"

namespace rengine {
    // Published at the end of a tick for each entity given to
    // Registry::markForDestroy(), just before its components are removed.
    struct EntityDestroyed {
        entity_t entity;
    };
}

#endif /* !ENTITYDESTROYED_HPP_ */
