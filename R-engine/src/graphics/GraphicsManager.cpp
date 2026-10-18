/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#include <iostream>

#include "GraphicsManager.hpp"
#include "Engine.hpp"

rengine::GraphicsManager::GraphicsManager(Engine &engine) :
    _engine(engine)
{}

void rengine::GraphicsManager::startup()
{
    auto const &config = _engine.getConfig();

    _window.emplace(sf::VideoMode({config.width, config.height}), config.title, sf::Style::Default);
    if (config.vsync) {
        _window->setVerticalSyncEnabled(true);
    } else {
        _window->setFramerateLimit(config.tickRate);
    }
    // Game coordinates are world coordinates, whatever the window size.
    _window->setView(sf::View(sf::FloatRect({0.f, 0.f}, config.worldSize)));
    _sprite.emplace(_engine.getResourceManager().getDefaultTexture());
}

void rengine::GraphicsManager::shutdown()
{
    _sprite.reset();
    _window.reset();
}

void rengine::GraphicsManager::clear()
{
    if (_window)
        _window->clear();
}

void rengine::GraphicsManager::draw(const DrawCommand& command)
{
    _commandsQueue.push_back(command);
}

void rengine::GraphicsManager::display() {
    if (!_window) {
        _commandsQueue.clear();
        return;
    }
    std::sort(_commandsQueue.begin(), _commandsQueue.end(), [](const DrawCommand& a, const DrawCommand& b) {
        return a.zIndex < b.zIndex;
    });

    for (const auto& cmd : _commandsQueue) {
        _sprite->setTexture(cmd.texture, true);
        if (cmd.textureRect.has_value()) {
            _sprite->setTextureRect(*cmd.textureRect);
        }
        _sprite->setPosition(cmd.position);
        _sprite->setRotation(cmd.rotation);
        _sprite->setScale(cmd.scale);

        _window->draw(*_sprite);
    }
    _commandsQueue.clear();
    _window->display();
}
