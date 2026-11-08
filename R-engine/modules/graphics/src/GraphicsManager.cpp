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
    _commandsQueue.push_back(std::make_unique<SpriteDrawCommand>(command));
}

void rengine::GraphicsManager::draw(const TextDrawCommand &command)
{
    _commandsQueue.push_back(std::make_unique<TextDrawCommand>(command));
}

void rengine::GraphicsManager::endFrame()
{
    if (!_window.isOpen())
        return;
    sf::RenderTarget &target =
        _colorblind.isActive() ? _colorblind.target() : static_cast<sf::RenderTarget &>(_window);

    target.clear();
    std::sort(_commandsQueue.begin(), _commandsQueue.end(),
              [](const std::unique_ptr<DrawCommand> &a, const std::unique_ptr<DrawCommand> &b) {
                  return a->zIndex < b->zIndex;
              });

    auto &resources = _engine.getModule<ResourceManager>();
    for (const auto &cmd : _commandsQueue) {
        auto const *spriteCmd = dynamic_cast<SpriteDrawCommand *>(cmd.get());
        auto const *textCmd = dynamic_cast<TextDrawCommand *>(cmd.get());

        if (spriteCmd) {
            _sprite.setTexture(resources.getTexture(spriteCmd->texture), true);
            if (spriteCmd->textureRect.has_value()) {
                _sprite.setTextureRect(*spriteCmd->textureRect);
            }
            _sprite.setPosition(spriteCmd->position);
            _sprite.setRotation(spriteCmd->rotation);
            _sprite.setScale(spriteCmd->scale);
            _window.draw(_sprite);
            target.draw(_sprite);
        } else if (textCmd) {
            _text.setFont(resources.getFont(textCmd->font));
            _text.setPosition(textCmd->position);
            _text.setString(textCmd->str);
            _text.setCharacterSize(textCmd->size);
            _text.setFillColor(textCmd->color);
            if (textCmd->centered) {
                auto const bounds = _text.getLocalBounds();
                _text.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y});
            } else {
                _text.setOrigin({0.f, 0.f});
            }
            _window.draw(_text);
            target.draw(_text);
        }
    }
    if (_colorblind.isActive())
        _colorblind.present(_window);
    _commandsQueue.clear();
    _window.display();
}
