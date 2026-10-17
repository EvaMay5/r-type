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
    _engine(engine),
    _sprite(engine.getRessourceManager().getDefaultTexture())
{}

void rengine::GraphicsManager::startup()
{
    auto const &config = _engine.getConfig();

    _window.create(sf::VideoMode({config.width, config.height}), config.title, sf::Style::Default);
    _camera = _window.getDefaultView();
    if (config.vsync) {
        _window.setVerticalSyncEnabled(true);
    } else {
        _window.setFramerateLimit(config.tickRate);
    }
}

void rengine::GraphicsManager::shutdown()
{
    _window.close();
}

void rengine::GraphicsManager::clear()
{
    _window.clear();
    _window.setView(_camera);
}

void rengine::GraphicsManager::draw(const DrawCommand& command)
{
    _commandsQueue.push_back(command);
}

void rengine::GraphicsManager::display() {
    std::sort(_commandsQueue.begin(), _commandsQueue.end(), [](const DrawCommand& a, const DrawCommand& b) {
        return a.zIndex < b.zIndex;
    });

    for (const auto& cmd : _commandsQueue) {
        _sprite.setTexture(cmd.texture, true);
        if (cmd.textureRect.has_value()) {
            _sprite.setTextureRect(*cmd.textureRect);
        }
        _sprite.setPosition(cmd.position);
        _sprite.setRotation(cmd.rotation);
        _sprite.setScale(cmd.scale);

        _window.draw(_sprite);
    }
    _commandsQueue.clear();
    _window.display();
}
