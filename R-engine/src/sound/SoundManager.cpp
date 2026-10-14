/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SoundManager
*/

#include "SoundManager.hpp"
#include "Engine.hpp"

rengine::SoundManager::SoundManager(Engine &engine) :
    _engine(engine),
    _music(NULL)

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
    for (auto it = _playing.begin(); it != _playing.end(); it++) {
        if (it->getStatus() == sf::SoundSource::Stopped) {
            it = _playing.erase(it);
        }
    }
    for (const auto &cmd : _commandsQueue) {
        if (!cmd.buffer)
            continue;

        sf::Sound &sound = _playing.emplace_back(*cmd.buffer);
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