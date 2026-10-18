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
#include "ActionState.hpp"

rengine::InputManager::InputManager(Engine &engine) : _engine(engine)
{
    bind(Key::Up, actions::Up);
    bind(Key::Down, actions::Down);
    bind(Key::Left, actions::Left);
    bind(Key::Right, actions::Right);
}

void rengine::InputManager::startup()
{
}

void rengine::InputManager::shutdown()
{
}

void rengine::InputManager::update()
{
    if (!_engine.getGraphicsManager().hasWindow())
        return;
    _engine.getGraphicsManager().window().handleEvents(
        [this](const sf::Event::Closed &e) {onClose(e);},
        [this](const sf::Event::FocusLost &e) {onFocusLost(e);},
        [this](const sf::Event::KeyPressed &e) {onKeyPressed(e);},
        [this](const sf::Event::KeyReleased &e) {onKeyReleased(e);}
    );
}

bool rengine::InputManager::isKeyDown(Key key) const
{
    auto idx = static_cast<std::size_t>(key);

    return key != Key::Unknown && idx < _keys.size() && _keys[idx];
}

bool rengine::InputManager::isKeyUp(Key key) const
{
    return !isKeyDown(key);
}

std::uint32_t rengine::InputManager::getActions() const
{
    std::uint32_t bits = 0;

    for (auto const &[key, action] : _bindings)
        if (isKeyDown(key))
            bits |= action;
    return bits;
}

void rengine::InputManager::onClose(const sf::Event::Closed &)
{
    _engine.quit();
}

void rengine::InputManager::onFocusLost(const sf::Event::FocusLost &)
{
    _keys.reset();
}

void rengine::InputManager::onKeyPressed(const sf::Event::KeyPressed &event)
{
    if (event.code != Key::Unknown && static_cast<std::size_t>(event.code) < _keys.size())
        _keys.set(static_cast<std::size_t>(event.code));
    _engine.getEventBus().publish(OnKeyPressed{event});
}

void rengine::InputManager::onKeyReleased(const sf::Event::KeyReleased &event)
{
    if (event.code != Key::Unknown && static_cast<std::size_t>(event.code) < _keys.size())
        _keys.reset(static_cast<std::size_t>(event.code));
    _engine.getEventBus().publish(OnKeyReleased{event});
}
