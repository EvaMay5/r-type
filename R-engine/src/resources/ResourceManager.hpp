/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#ifndef RESOURCEMANAGER_HPP_
#define RESOURCEMANAGER_HPP_

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace rengine
{
    class Engine;

    class ResourceManager
    {
    public:
        ResourceManager(Engine &engine);

        void startup();
        void shutdown();

        void setRoot(std::filesystem::path root) { _root = std::move(root); }
        std::filesystem::path const &getRoot() const { return _root; }
        std::filesystem::path resolve(std::filesystem::path const &path) const;

        sf::Texture &getTexture(std::string const &path);
        sf::Texture &getDefaultTexture();
        sf::SoundBuffer &getSoundBuffer(std::string const &path);
        sf::Font &getFont(std::string const &path);

    private:
        Engine &_engine;
        std::filesystem::path _root;
        std::unordered_map<std::string, sf::Texture> _textures;
        std::optional<sf::Texture> _defaultTexture;
        std::unordered_map<std::string, sf::SoundBuffer> _soundBuffers;
        std::unordered_map<std::string, sf::Font> _fonts;

        template <typename Asset, typename Loader>
        Asset &getOrLoad(
            std::unordered_map<std::string, Asset> &cache,
            std::string const &key,
            std::filesystem::path const &file,
            Loader load)
        {
            if (auto it = cache.find(key); it != cache.end())
            {
                return it->second;
            }
            Asset asset;
            if (!load(asset, file))
            {
                throw std::runtime_error("ResourceManager: cannot load " + file.string());
            }
            return cache.emplace(key, std::move(asset)).first->second;
        }
    };
}

#endif /* !RESOURCEMANAGER_HPP_ */
