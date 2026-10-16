/*
** EPITECH PROJECT, 2026
** R-Type
** File description:
** CollisionEvent
*/

#ifndef COLLISIONEVENT_HPP_
    #define COLLISIONEVENT_HPP_

    #include "Entity.hpp"

namespace rengine {
    struct CollisionEvent {
        entity_t e1;
        entity_t e2;
    };
}

#endif /* !COLLISIONEVENT_HPP_ */
