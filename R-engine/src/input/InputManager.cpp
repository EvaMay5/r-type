/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputManager
*/

#include "Engine.hpp"
#include "InputManager.hpp"
#include "OnKeyPressed.hpp"
#include "OnKeyReleased.hpp"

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

void rengine::InputManager::onClose(const sf::Event::Closed &)
{
    _engine.quit();
}

void rengine::InputManager::onKeyPressed(const sf::Event::KeyPressed &event)
{
    _engine.getEventBus().publish(OnKeyPressed{event});
}

void rengine::InputManager::onKeyReleased(const sf::Event::KeyReleased &event)
{
    _engine.getEventBus().publish(OnKeyReleased{event});
}
