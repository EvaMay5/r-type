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
#include <functional>
#include <memory>
#include <list>
#include <vector>
#include <SFML/Audio/Music.hpp>
#include <SFML/Audio/Listener.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector3.hpp>
#include "IModule.hpp"

namespace rengine
{
    class Engine;

    struct SoundCommand {
        std::reference_wrapper<const sf::SoundBuffer> buffer;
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

    // Audio module: sound effects (many at once) and one streamed music.
    // Requires the ResourceManager module (paths are resolved by it).
    class SoundManager : public IModule
    {
    public:
        SoundManager(Engine &engine);
        ~SoundManager() override = default;
        void startup() override;
        void shutdown() override;
        void beginFrame() override { update(); }
        void stopAll();
        void play(const SoundCommand &command);
        void update();
        void playMusic(std::string const &path, float volume = 50.f);
        void stopMusic();
        void setMasterVolume(float volume) { sf::Listener::setGlobalVolume(volume); }

    private:
        Engine &_engine;
        std::vector<SoundCommand> _commandsQueue;
        std::list<sf::Sound> _playing;
        std::unique_ptr<sf::Music> _music;
    };
}
#endif /* !SOUNDMANAGER_HPP_ */
