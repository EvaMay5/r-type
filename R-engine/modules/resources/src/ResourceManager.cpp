/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#include <stdexcept>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Image.hpp>
#include "ResourceManager.hpp"
#include "Engine.hpp"

rengine::ResourceManager::ResourceManager(Engine &engine, std::filesystem::path root) :
    _engine(engine),
    _root(std::move(root))
{
    sf::Image img(sf::Vector2u(32, 32), sf::Color::Magenta);
    if (!_defaultTexture.loadFromImage(img))
        throw std::runtime_error("ResourceManager: cannot create the default texture");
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
    if (!texture.loadFromFile(resolve(path))) {
        return _textures.emplace(path, _defaultTexture).first->second;
    }
    return _textures.emplace(path, std::move(texture)).first->second;
}

sf::SoundBuffer &rengine::ResourceManager::getSoundBuffer(std::string const &path)
{
    if (auto it = _soundBuffers.find(path); it != _soundBuffers.end()) {
        return it->second;
    }
    sf::SoundBuffer sound;
    if (!sound.loadFromFile(resolve(path))) {
        return _soundBuffers.emplace(path, sf::SoundBuffer()).first->second;
    }
    return _soundBuffers.emplace(path, std::move(sound)).first->second;
}

sf::Font &rengine::ResourceManager::getFont(std::string const &path)
{
    return getOrLoad(
        _fonts, path, resolve(path),
        [](sf::Font &font, std::filesystem::path const &f) { return font.openFromFile(f); });
}
