/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GraphicsManager
*/

#include <algorithm>
#include <iostream>
#include <type_traits>
#include <variant>

#include "GraphicsManager.hpp"
#include "Engine.hpp"
#include "ResourceManager.hpp"
#include "Sprite.hpp"
#include "Animation.hpp"
#include "ScrollingBackground.hpp"
#include "Interpolation.hpp"
#include "BackgroundScrollSystem.hpp"
#include "InterpolationSystem.hpp"
#include "AnimationSystem.hpp"
#include "DrawSystem.hpp"

rengine::GraphicsManager::GraphicsManager(Engine &engine, WindowConfig config) :
    _engine(engine),
    _config(std::move(config)),
    _sprite(engine.getModule<ResourceManager>().getTexture(ResourceManager::DEFAULT_TEXTURE)),
    _text(_font)
{
    auto &r = _engine.getRegistry();

    _colorblind.setMode(_config.colorblind);

    r.registerComponent<Sprite>();
    r.registerComponent<Text>();
    r.registerComponent<Animation>();
    r.registerComponent<ScrollingBackground>();
    r.registerComponent<Interpolation>();
    _engine.registerSystem(std::make_unique<BackgroundScrollSystem>(), SystemStage::Render);
    _engine.registerSystem(std::make_unique<InterpolationSystem>(), SystemStage::Render);
    _engine.registerSystem(std::make_unique<AnimationSystem>(), SystemStage::Render);
    _engine.registerSystem(std::make_unique<DrawSystem>(), SystemStage::Render);
}

void rengine::GraphicsManager::startup()
{
    auto const world = _engine.getConfig().worldSize;

    _window.create(sf::VideoMode({_config.width, _config.height}), _config.title,
                   sf::Style::Default);
    auto const desktop = sf::Vector2i(sf::VideoMode::getDesktopMode().size);
    auto const size = sf::Vector2i(_window.getSize());
    _window.setPosition(
        {std::max(0, (desktop.x - size.x) / 2), std::max(0, (desktop.y - size.y) / 2)});
    _window.setVerticalSyncEnabled(_config.vsync);
    _window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {world.x, world.y})));
    _colorblind.init(_window);
}

void rengine::GraphicsManager::setTitle(std::string const &title)
{
    if (_window.isOpen())
        _window.setTitle(title);
}

void rengine::GraphicsManager::setColorblindMode(ColorBlindMode mode, bool simulate)
{
    _colorblind.setMode(mode, simulate);
}

rengine::ColorBlindMode rengine::GraphicsManager::getColorblindMode() const
{
    return _colorblind.getColorblindMode();
}

void rengine::GraphicsManager::shutdown()
{
    _window.close();
}

void rengine::GraphicsManager::draw(const SpriteDrawCommand &command)
{
    _commandsQueue.emplace_back(command);
}

void rengine::GraphicsManager::draw(const TextDrawCommand &command)
{
    _commandsQueue.emplace_back(command);
}

void rengine::GraphicsManager::endFrame()
{
    if (!_window.isOpen())
        return;
    sf::RenderTarget &target =
        _colorblind.isActive() ? _colorblind.target() : static_cast<sf::RenderTarget &>(_window);

    target.clear();
    std::sort(_commandsQueue.begin(), _commandsQueue.end(),
              [](AnyDrawCommand const &a, AnyDrawCommand const &b) {
                  auto const zIndex = [](DrawCommand const &c) { return c.zIndex; };
                  return std::visit(zIndex, a) < std::visit(zIndex, b);
              });

    auto &resources = _engine.getModule<ResourceManager>();
    for (const auto &cmd : _commandsQueue) {
        std::visit(
            [&](auto const &command) {
                using T = std::decay_t<decltype(command)>;
                if constexpr (std::is_same_v<T, SpriteDrawCommand>) {
                    _sprite.setTexture(resources.getTexture(command.texture), true);
                    if (command.textureRect.has_value()) {
                        _sprite.setTextureRect(*command.textureRect);
                    }
                    _sprite.setPosition(command.position);
                    _sprite.setRotation(command.rotation);
                    _sprite.setScale(command.scale);
                    _window.draw(_sprite);
                    target.draw(_sprite);
                } else {
                    _text.setFont(resources.getFont(command.font));
                    _text.setPosition(command.position);
                    _text.setString(command.str);
                    _text.setCharacterSize(command.size);
                    _text.setFillColor(command.color);
                    if (command.centered) {
                        auto const bounds = _text.getLocalBounds();
                        _text.setOrigin(
                            {bounds.position.x + bounds.size.x / 2.f, bounds.position.y});
                    } else {
                        _text.setOrigin({0.f, 0.f});
                    }
                    _window.draw(_text);
                    target.draw(_text);
                }
            },
            cmd);
    }
    if (_colorblind.isActive())
        _colorblind.present(_window);
    _commandsQueue.clear();
    _window.display();
}
