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
    _engine.getGraphicsManager().window().handleEvents(
        [this](const sf::Event::Closed &e) {onClose(e);},
        [this](const sf::Event::KeyPressed &e) {onKeyPressed(e);},
        [this](const sf::Event::KeyReleased &e) {onKeyReleased(e);}
    );
}

bool rengine::InputManager::isKeyDown(Key key) const
{
    return sf::Keyboard::isKeyPressed(key);
}

bool rengine::InputManager::isKeyUp(Key key) const
{
    return !sf::Keyboard::isKeyPressed(key);
}

void rengine::InputManager::addKeyPressedCallback(KeyPressedCallback f)
{
    _keyPressedCallbacks.push_back(f);
}

void rengine::InputManager::addKeyReleasedCallback(KeyReleasedCallback f)
{
    _keyReleasedCallbacks.push_back(f);
}

void rengine::InputManager::onClose(const sf::Event::Closed &)
{
    _engine.quit();
}

void rengine::InputManager::onKeyPressed(const sf::Event::KeyPressed &event)
{
    for (const auto &callback : _keyPressedCallbacks) {
        callback(event);
    }
}

void rengine::InputManager::onKeyReleased(const sf::Event::KeyReleased &event)
{
    for (const auto &callback : _keyReleasedCallbacks) {
        callback(event);
    }
}
