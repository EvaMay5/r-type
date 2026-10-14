/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SoundManager
*/

#ifndef SOUNDMANAGER_HPP_
    #define SOUNDMANAGER_HPP_

#include <filesystem>
#include <string>
#include <unordered_map>
#include <iostream>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace rengine
{
    class Engine;

    struct SoundCommand {
        const std::shared_ptr<sf::SoundBuffer> buffer = nullptr;
        float volume = 100.f;
        float pitch = 1.f;
        float pan = 0.f;
        sf::Vector3f position{0.f, 0.f, 0.f};
        bool spatialized = false;
        float minDistance = 1.f;
        float attenuation = 1.f;
        bool loop = false;
        sf::Time playingOffset = sf::Time::Zero;
        int priority = 0;
    };

class SoundManager
    {
    public:
        SoundManager(Engine &engine);
        ~SoundManager() = default;
        void startup();
        void shutdown();
        void stopAll();
        void play(const SoundCommand &command);
        void update();
        void setMasterVolume(float volume) { sf::Listener::setGlobalVolume(volume); }

    private:
        Engine &_engine;
        std::vector<SoundCommand> _commandsQueue;
        std::vector<sf::Sound> _playing;
        std::unique_ptr<sf::Music> _music;
    };
}
#endif /* !SOUNDMANAGER_HPP_ */
