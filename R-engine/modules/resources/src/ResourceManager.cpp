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
    loadDefaults();
}

void rengine::ResourceManager::loadDefaults()
{
    sf::Image img(sf::Vector2u(32, 32), sf::Color::Magenta);
    sf::Texture &texture = _textures.emplace_back();
    if (!texture.loadFromImage(img))
        throw std::runtime_error("ResourceManager: cannot create the default texture");
    _sounds.emplace_back();
}

void rengine::ResourceManager::shutdown()
{
    _textures.clear();
    _textureIds.clear();
    _sounds.clear();
    _soundIds.clear();
    _fonts.clear();
    _fontIds.clear();
    loadDefaults();
}

std::filesystem::path rengine::ResourceManager::resolve(std::filesystem::path const &path) const
{
    return _root / path;
}

rengine::TextureId rengine::ResourceManager::loadTexture(std::string const &path)
{
    if (auto it = _textureIds.find(path); it != _textureIds.end())
        return it->second;
    sf::Texture texture;
    TextureId id = DEFAULT_TEXTURE;
    if (texture.loadFromFile(resolve(path))) {
        id = TextureId{static_cast<std::uint32_t>(_textures.size())};
        _textures.push_back(std::move(texture));
    }
    _textureIds.emplace(path, id);
    return id;
}

rengine::SoundId rengine::ResourceManager::loadSound(std::string const &path)
{
    if (auto it = _soundIds.find(path); it != _soundIds.end())
        return it->second;
    sf::SoundBuffer sound;
    SoundId id = DEFAULT_SOUND;
    if (sound.loadFromFile(resolve(path))) {
        id = SoundId{static_cast<std::uint32_t>(_sounds.size())};
        _sounds.push_back(std::move(sound));
    }
    _soundIds.emplace(path, id);
    return id;
}

rengine::FontId rengine::ResourceManager::loadFont(std::string const &path)
{
    if (auto it = _fontIds.find(path); it != _fontIds.end())
        return it->second;
    sf::Font font;
    if (!font.openFromFile(resolve(path)))
        throw std::runtime_error("ResourceManager: cannot load " + resolve(path).string());
    FontId id{static_cast<std::uint32_t>(_fonts.size())};
    _fonts.push_back(std::move(font));
    _fontIds.emplace(path, id);
    return id;
}

sf::Texture &rengine::ResourceManager::getTexture(TextureId id)
{
    if (id.value >= _textures.size())
        return _textures[DEFAULT_TEXTURE.value];
    return _textures[id.value];
}

sf::SoundBuffer &rengine::ResourceManager::getSound(SoundId id)
{
    if (id.value >= _sounds.size())
        return _sounds[DEFAULT_SOUND.value];
    return _sounds[id.value];
}

sf::Font &rengine::ResourceManager::getFont(FontId id)
{
    if (id.value >= _fonts.size())
        throw std::out_of_range("ResourceManager: unknown font id " + std::to_string(id.value));
    return _fonts[id.value];
}
