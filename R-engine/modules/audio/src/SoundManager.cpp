/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SoundManager
*/

#include "SoundManager.hpp"
#include "Engine.hpp"
#include "ResourceManager.hpp"

rengine::SoundManager::SoundManager(Engine &engine) :
    _engine(engine),
    _music(nullptr)

{}

void rengine::SoundManager::shutdown()
{
    stopAll();
    _commandsQueue.clear();
    _playing.clear();
    _music.reset();
}

void rengine::SoundManager::stopAll()
{
    for (auto &sound : _playing)
        sound.stop();
    _playing.clear();
    _commandsQueue.clear();
    if (_music)
        _music->stop();
}

void rengine::SoundManager::startup()
{
    _commandsQueue.reserve(64);
    setMasterVolume(100.f);
}

void rengine::SoundManager::play(const SoundCommand &command)
{
    _commandsQueue.push_back(command);
}

void rengine::SoundManager::update()
{
    for (auto it = _playing.begin(); it != _playing.end();) {
        if (it->getStatus() == sf::SoundSource::Status::Stopped)
            it = _playing.erase(it);
        else
            ++it;
    }
    auto &resources = _engine.getModule<ResourceManager>();
    for (const auto &cmd : _commandsQueue) {
        sf::Sound &sound = _playing.emplace_back(resources.getSound(cmd.sound));
        sound.setVolume(cmd.volume);
        sound.setPitch(cmd.pitch);
        sound.setPan(cmd.pan);
        sound.setLooping(cmd.loop);
        sound.setSpatializationEnabled(cmd.spatialized);
        sound.setPosition(cmd.position);
        sound.setMinDistance(cmd.minDistance);
        sound.setAttenuation(cmd.attenuation);
        sound.setPlayingOffset(cmd.playingOffset);
        sound.play();
    }
    _commandsQueue.clear();
}

void rengine::SoundManager::playMusic(std::string const &path, float volume)
{
    _music = std::make_unique<sf::Music>();
    if (!_music->openFromFile(_engine.getModule<ResourceManager>().resolve(path))) {
        _music.reset();
        return;
    }
    _music->setLooping(true);
    _music->setVolume(volume);
    _music->play();
}

void rengine::SoundManager::stopMusic()
{
    if (_music)
        _music->stop();
    _music.reset();
}