/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ClientSceneBindings
*/

#include <memory>
#include <string>
#include "ClientSceneBindings.hpp"
#include "Engine.hpp"
#include "ResourceManager.hpp"
#include "ScrollingBackground.hpp"
#include "SoundManager.hpp"
#include "Sprite.hpp"
#include "Text.hpp"

using json = nlohmann::json;

namespace {
    class MusicBehavior : public rengine::ISceneBehavior
    {
    public:
        MusicBehavior(json const &params, std::shared_ptr<std::string> playing) :
            _file(params.value("file", "")),
            _volume(params.value("volume", 50.f)),
            _stop(params.value("stop", false)),
            _playing(std::move(playing))
        {
            if (!_stop && _file.empty())
                throw std::invalid_argument("music: \"file\" or \"stop\" is required");
        }

        void onEnter(rengine::SceneManager &, rengine::Engine &engine) override
        {
            auto &sound = engine.getModule<rengine::SoundManager>();

            if (_stop) {
                sound.stopMusic();
                _playing->clear();
            } else if (*_playing != _file) {
                sound.playMusic(_file, _volume);
                *_playing = _file;
            }
        }

    private:
        std::string _file;
        float _volume;
        bool _stop;
        std::shared_ptr<std::string> _playing;
    };
}

void rengine::registerClientSceneBindings(SceneManager &scenes, Engine &engine)
{
    auto &resources = engine.getModule<ResourceManager>();

    scenes.registerComponent<Sprite>("Sprite", [&resources](json const &p) {
        TextureId const texture = resources.loadTexture(p.at("texture").get<std::string>());
        Sprite sprite(texture, p.value("z", 0));

        if (p.value("repeated", false))
            resources.getTexture(texture).setRepeated(true);
        if (auto const rect = p.find("rect"); rect != p.end())
            sprite.textureRect = sf::IntRect({rect->at(0).get<int>(), rect->at(1).get<int>()},
                                             {rect->at(2).get<int>(), rect->at(3).get<int>()});
        sprite.visible = p.value("visible", true);
        return sprite;
    });
    scenes.registerComponent<Text>("Text", [&resources](json const &p) {
        Text text(p.at("text").get<std::string>(),
                  resources.loadFont(p.at("font").get<std::string>()), p.value("size", 24));

        text.zIndex = p.value("z", 0);
        text.visible = p.value("visible", true);
        text.centered = p.value("centered", false);
        if (auto const color = p.find("color"); color != p.end())
            text.color =
                sf::Color(color->at(0).get<std::uint8_t>(), color->at(1).get<std::uint8_t>(),
                          color->at(2).get<std::uint8_t>());
        return text;
    });
    scenes.registerComponent<ScrollingBackground>("ScrollingBackground", [](json const &p) {
        return ScrollingBackground(p.value("frameDuration", 50));
    });

    auto playing = std::make_shared<std::string>();
    scenes.registerBehavior("music", [playing](json const &params) {
        return std::make_unique<MusicBehavior>(params, playing);
    });
}
