/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ClientBindings
*/

#include <string>
#include <utility>
#include <vector>
#include "ClientBindings.hpp"
#include "Engine.hpp"
#include "ScriptManager.hpp"
#include "ResourceManager.hpp"
#include "GraphicsManager.hpp"
#include "InputManager.hpp"
#include "SoundManager.hpp"
#include "Sprite.hpp"

namespace {
    void bindInput(sol::state &lua, rengine::InputManager &input)
    {
        using Key = rengine::InputManager::Key;
        sol::table keys = lua.create_named_table("KEYBOARD");

        for (int i = 0; i < 26; ++i)
            keys[std::string(1, static_cast<char>('A' + i))] = static_cast<int>(Key::A) + i;
        for (int i = 0; i < 10; ++i)
            keys["NUM" + std::to_string(i)] = static_cast<int>(Key::Num0) + i;
        std::vector<std::pair<char const *, Key>> const named = {
            {"SPACE", Key::Space},         {"ENTER", Key::Enter},
            {"ESCAPE", Key::Escape},       {"TAB", Key::Tab},
            {"BACKSPACE", Key::Backspace}, {"LSHIFT", Key::LShift},
            {"RSHIFT", Key::RShift},       {"LCONTROL", Key::LControl},
            {"RCONTROL", Key::RControl},   {"LALT", Key::LAlt},
            {"RALT", Key::RAlt},           {"LEFT", Key::Left},
            {"RIGHT", Key::Right},         {"UP", Key::Up},
            {"DOWN", Key::Down},
        };
        for (auto const &[name, key] : named)
            keys[name] = static_cast<int>(key);

        lua.set_function("KeyIsDown",
                         [&input](int key) { return input.isKeyDown(static_cast<Key>(key)); });
        lua.set_function("KeyIsUp",
                         [&input](int key) { return input.isKeyUp(static_cast<Key>(key)); });
    }

    void bindAudio(sol::state &lua, rengine::SoundManager &sound, rengine::ResourceManager &res)
    {
        lua.set_function(
            "PlaySound", [&sound, &res](std::string const &path, sol::optional<float> volume) {
                sound.play({.buffer = res.getSoundBuffer(path), .volume = volume.value_or(100.f)});
            });
        lua.set_function("PlayMusic",
                         [&sound](std::string const &path, sol::optional<float> volume) {
                             sound.playMusic(path, volume.value_or(50.f));
                         });
        lua.set_function("StopMusic", [&sound] { sound.stopMusic(); });
        lua.set_function("SetMasterVolume",
                         [&sound](float volume) { sound.setMasterVolume(volume); });
    }

    void bindGraphics(rengine::ScriptManager &scripts, rengine::GraphicsManager &graphics,
                      rengine::ResourceManager &res)
    {
        using rengine::Sprite;
        sol::state &lua = scripts.lua();

        lua.new_usertype<Sprite>(
            "Sprite",
            sol::factories([&res](std::string const &path) { return Sprite(res.getTexture(path)); },
                           [&res](std::string const &path, int zIndex) {
                               return Sprite(res.getTexture(path), zIndex);
                           },
                           [&res](std::string const &path, int x, int y, int w, int h) {
                               return Sprite(res.getTexture(path), x, y, w, h);
                           },
                           [&res](std::string const &path, int x, int y, int w, int h, int zIndex) {
                               return Sprite(res.getTexture(path), x, y, w, h, zIndex);
                           }),
            "zIndex", &Sprite::zIndex, "visible", &Sprite::visible, "setTexture",
            [&res](Sprite &sprite, std::string const &path) {
                sprite.texture = res.getTexture(path);
            },
            "setTextureRect",
            [](Sprite &sprite, int x, int y, int w, int h) {
                sprite.textureRect = sf::IntRect({x, y}, {w, h});
            },
            "clearTextureRect", [](Sprite &sprite) { sprite.textureRect.reset(); });
        scripts.bindComponent<Sprite>("Sprite");
        lua.set_function("SetTitle",
                         [&graphics](std::string const &title) { graphics.setTitle(title); });
    }
}

void rengine::bindClientModules(Engine &engine)
{
    auto &scripts = engine.getModule<ScriptManager>();
    auto *res = engine.findModule<ResourceManager>();

    if (auto *input = engine.findModule<InputManager>())
        bindInput(scripts.lua(), *input);
    if (auto *sound = engine.findModule<SoundManager>(); sound && res)
        bindAudio(scripts.lua(), *sound, *res);
    if (auto *graphics = engine.findModule<GraphicsManager>(); graphics && res)
        bindGraphics(scripts, *graphics, *res);
}
