/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ResourceManager
*/

#ifndef RESOURCEMANAGER_HPP_
    #define RESOURCEMANAGER_HPP_

#include <filesystem>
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
        explicit ResourceManager(Engine &engine) : _engine(engine) {}

        void startup();
        void shutdown();

        void setRoot(std::filesystem::path root) { _root = std::move(root); }
        std::filesystem::path const &root() const { return _root; }
        std::filesystem::path resolve(std::filesystem::path const &path) const;

        sf::Texture &getTexture(std::string const &path);
        sf::SoundBuffer &getSoundBuffer(std::string const &path);
        sf::Font &getFont(std::string const &path);

    private:
        Engine &_engine;
        std::filesystem::path _root;
        std::unordered_map<std::string, sf::Texture> _textures;
        std::unordered_map<std::string, sf::SoundBuffer> _soundBuffers;
        std::unordered_map<std::string, sf::Font> _fonts;
    };
}

#endif /* !RESOURCEMANAGER_HPP_ */
