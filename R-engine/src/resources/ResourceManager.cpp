/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#include <stdexcept>
#include "ResourceManager.hpp"
#include "Engine.hpp"

rengine::ResourceManager::ResourceManager(Engine &engine) : _engine(engine)
{
    sf::Image img(sf::Vector2u(32, 32), sf::Color::Magenta);
    _defaultTexture.loadFromImage(img);
}

void rengine::ResourceManager::startup()
{
    if (_root.empty()) {
        _root = _engine.getConfig().assetsRoot;
    }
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
        return _textures.emplace(path, _defaultTexture).first->second;
    }
    return _textures.emplace(path, std::move(texture)).first->second;
}

sf::SoundBuffer &rengine::ResourceManager::getSoundBuffer(std::string const &path)
{
    return getOrLoad(_soundBuffers, path, resolve(path),
        [](sf::SoundBuffer &b, std::filesystem::path const &f) { return b.loadFromFile(f); });
}

sf::Font &rengine::ResourceManager::getFont(std::string const &path)
{
    return getOrLoad(_fonts, path, resolve(path),
        [](sf::Font &font, std::filesystem::path const &f) { return font.openFromFile(f); });
}
