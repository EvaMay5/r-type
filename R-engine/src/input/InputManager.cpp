/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputManager
*/

#include "InputManager.hpp"
#include "Engine.hpp"

void rengine::InputManager::startup()
{
}

void rengine::InputManager::shutdown()
{
}

void rengine::InputManager::update()
{
    auto &window = _engine.getGraphicsManager().window();
    while (auto const event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            _engine.quit();
        }
    }
}

bool rengine::InputManager::isKeyDown(Key key) const
{
    return false;
}

bool rengine::InputManager::isKeyPressed(Key key) const
{
    return sf::Keyboard::isKeyPressed(key);
}

bool rengine::InputManager::isKeyReleased(Key key) const
{
    return false;
}

void rengine::InputManager::_set(Key key, bool value)
{
    // set le status de la clé
}
