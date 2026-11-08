/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** AnimationFinished.hpp
*/

#ifndef ANIMATIONFINISHED_HPP_
#define ANIMATIONFINISHED_HPP_

#include <string>
#include "Entity.hpp"

namespace rengine {
    struct AnimationFinished
    {
        entity_t entity;
        std::string clip;
    };
}

#endif /* !ANIMATIONFINISHED_HPP_ */
