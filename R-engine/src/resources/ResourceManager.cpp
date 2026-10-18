/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#include <iostream>
#include <stdexcept>
#include "ResourceManager.hpp"
#include "Engine.hpp"

rengine::ResourceManager::ResourceManager(Engine &engine) :
    _engine(engine),
    _root(engine.getConfig().assetsRoot)
{}

void rengine::ResourceManager::startup()
{
}

sf::Texture &rengine::ResourceManager::getDefaultTexture()
{
    // Created on first use: a texture needs an OpenGL context, which a
    // headless server never has.
    if (!_defaultTexture) {
        sf::Image img(sf::Vector2u(32, 32), sf::Color::Magenta);
        _defaultTexture.emplace();
        if (!_defaultTexture->loadFromImage(img))
            std::cerr << "[Resources] cannot create the default texture" << std::endl;
    }
    return *_defaultTexture;
}

void rengine::ResourceManager::shutdown()
{
    _textures.clear();
    _soundBuffers.clear();
    _fonts.clear();
}

std::filesystem::path rengine::ResourceManager::resolve(std::filesystem::path const &path) const
{
    return _root / path;
}

sf::Texture &rengine::ResourceManager::getTexture(std::string const &path)
{
    if (auto it = _textures.find(path); it != _textures.end()) {
        return it->second;
    }
    sf::Texture texture;
    if (!texture.loadFromFile(resolve(path)))
    {
        std::cerr << "[Resources] cannot load texture " << resolve(path) << std::endl;
        return _textures.emplace(path, getDefaultTexture()).first->second;
    }
    return _textures.emplace(path, std::move(texture)).first->second;
}

sf::SoundBuffer &rengine::ResourceManager::getSoundBuffer(std::string const &path)
{
    if (auto it = _soundBuffers.find(path); it != _soundBuffers.end()) {
        return it->second;
    }
    sf::SoundBuffer sound;
    if (!sound.loadFromFile(resolve(path)))
    {
        std::cerr << "[Resources] cannot load sound " << resolve(path) << std::endl;
        return _soundBuffers.emplace(path, sf::SoundBuffer()).first->second;
    }
    return _soundBuffers.emplace(path, std::move(sound)).first->second;
}

sf::Font &rengine::ResourceManager::getFont(std::string const &path)
{
    return getOrLoad(_fonts, path, resolve(path),
        [](sf::Font &font, std::filesystem::path const &f) { return font.openFromFile(f); });
}
