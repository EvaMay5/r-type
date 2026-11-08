/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#ifndef RESOURCEMANAGER_HPP_
#define RESOURCEMANAGER_HPP_

#include <deque>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <iostream>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>
#include "IModule.hpp"
#include "ResourceId.hpp"

namespace rengine {
    class Engine;

    class ResourceManager : public IModule
    {
    public:
        static constexpr TextureId DEFAULT_TEXTURE{0};
        static constexpr SoundId DEFAULT_SOUND{0};

        ResourceManager(Engine &engine, std::filesystem::path root = "assets");

        void shutdown() override;

        void setRoot(std::filesystem::path root) { _root = std::move(root); }
        std::filesystem::path const &getRoot() const { return _root; }
        std::filesystem::path resolve(std::filesystem::path const &path) const;

        TextureId loadTexture(std::string const &path);
        SoundId loadSound(std::string const &path);
        FontId loadFont(std::string const &path);

        sf::Texture &getTexture(TextureId id);
        sf::SoundBuffer &getSound(SoundId id);
        sf::Font &getFont(FontId id);

    private:
        Engine &_engine;
        std::filesystem::path _root;

        std::deque<sf::Texture> _textures;
        std::unordered_map<std::string, TextureId> _textureIds;
        std::deque<sf::SoundBuffer> _sounds;
        std::unordered_map<std::string, SoundId> _soundIds;
        std::deque<sf::Font> _fonts;
        std::unordered_map<std::string, FontId> _fontIds;

        void loadDefaults();
    };
}

#endif /* !RESOURCEMANAGER_HPP_ */
