/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#include "GraphicsManager.hpp"
#include "Engine.hpp"
#include "systems/DrawSystem.hpp"

void rengine::GraphicsManager::startup()
{
    auto const &config = _engine.config();

    _window.create(sf::VideoMode({config.width, config.height}), config.title);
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

void rengine::GraphicsManager::draw()
{
    _window.clear();
    DrawSystem{}(_engine.registry(), _engine.resources(), _window);
    _window.display();
}
