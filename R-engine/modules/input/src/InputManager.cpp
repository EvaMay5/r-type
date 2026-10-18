/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** InputManager
*/

#include "Engine.hpp"
#include "InputManager.hpp"
#include "GraphicsManager.hpp"
#include "Controllable.hpp"
#include "ControlSystem.hpp"
#include "OnKeyPressed.hpp"
#include "OnKeyReleased.hpp"

rengine::InputManager::InputManager(Engine &engine) : _engine(engine)
{
    _engine.getModule<GraphicsManager>(); // throws early if the window module is missing
    _engine.getRegistry().registerComponent<Controllable>();
    _engine.registerSystem(std::make_unique<ControlSystem>());
}

void rengine::InputManager::beginFrame()
{
    _engine.getModule<GraphicsManager>().window().handleEvents(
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
