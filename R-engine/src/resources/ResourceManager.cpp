/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#include <stdexcept>
#include "ResourceManager.hpp"
#include "Engine.hpp"

namespace
{
    template <typename Asset, typename Loader>
    Asset &getOrLoad(std::unordered_map<std::string, Asset> &cache,
        std::string const &key, std::filesystem::path const &file, Loader load)
    {
        if (auto it = cache.find(key); it != cache.end()) {
            return it->second;
        }
        Asset asset;
        if (!load(asset, file)) {
            throw std::runtime_error("ResourceManager: cannot load " + file.string());
        }
        return cache.emplace(key, std::move(asset)).first->second;
    }
}

void rengine::ResourceManager::startup()
{
    if (_root.empty()) {
        _root = _engine.config().assetsRoot;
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
    return getOrLoad(_textures, path, resolve(path),
        [](sf::Texture &t, std::filesystem::path const &f) { return t.loadFromFile(f); });
}

sf::SoundBuffer &rengine::ResourceManager::getSoundBuffer(std::string const &path)
{
    return getOrLoad(_soundBuffers, path, resolve(path),
        [](sf::SoundBuffer &b, std::filesystem::path const &f) { return b.loadFromFile(f); });
}

sf::Font &rengine::ResourceManager::getFont(std::string const &path)
{
    return getOrLoad(_fonts, path, resolve(path),
        [](sf::Font &font, std::filesystem::path const &f) { return font.loadFromFile(f); });
}
