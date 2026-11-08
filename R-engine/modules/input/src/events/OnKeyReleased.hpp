/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** KeyReleasedEvent.hpp
*/

#ifndef ONKEYRELEASED_HPP_
#define ONKEYRELEASED_HPP_

#include <SFML/Graphics.hpp>

namespace rengine {
    struct OnKeyReleased
    {
        const sf::Event::KeyReleased &event;
    };
}

#endif /* ONKEYRELEASED_HPP_ */
