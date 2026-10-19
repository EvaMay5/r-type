/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#include <algorithm>
#include <iostream>
#include "GraphicsManager.hpp"
#include "Engine.hpp"

rengine::GraphicsManager::GraphicsManager(Engine &engine) :
    _engine(engine)
{}

void rengine::GraphicsManager::startup()
{
    auto const &config = _engine.getConfig();

    if (config.headless)
        return;
    _sprite.emplace(_engine.getRessourceManager().getDefaultTexture());
    _window.emplace(sf::VideoMode({config.width, config.height}), config.title, sf::Style::Default);
    auto const desktop = sf::Vector2i(sf::VideoMode::getDesktopMode().size);
    auto const size = sf::Vector2i(_window->getSize());
    _window->setPosition({std::max(0, (desktop.x - size.x) / 2), std::max(0, (desktop.y - size.y) / 2)});
    if (config.vsync) {
        _window->setVerticalSyncEnabled(true);
    } else {
        _window->setFramerateLimit(config.tickRate);
    }
}

void rengine::GraphicsManager::shutdown()
{
    if (_window)
        _window->close();
}

void rengine::GraphicsManager::clear()
{
    if (!isOpen())
        return;
    _window->clear();
}

void rengine::GraphicsManager::draw(const DrawCommand& command)
{
    if (!isOpen())
        return;
    _commandsQueue.push_back(command);
}

void rengine::GraphicsManager::display() {
    if (!isOpen() || !_sprite)
        return;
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
