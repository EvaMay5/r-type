/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** WaitKeyBehavior
*/

#ifndef BLOCKBREAK_WAITKEYBEHAVIOR_HPP_
#define BLOCKBREAK_WAITKEYBEHAVIOR_HPP_

#include <stdexcept>
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include "Engine.hpp"
#include "ISceneBehavior.hpp"
#include "InputManager.hpp"
#include "SceneManager.hpp"

namespace blockbreak {
    // Emits an outcome when a key is pressed: {"type": "waitKey", "key": "Space", "emit": "start"}.
    // The key must be released first, so the key that ended the previous scene does not count.
    class WaitKeyBehavior : public rengine::ISceneBehavior
    {
    public:
        using Key = rengine::InputManager::Key;

        explicit WaitKeyBehavior(nlohmann::json const &params) :
            _key(parseKey(params.value("key", "Space"))),
            _outcome(params.value("emit", "done"))
        {}

        void onUpdate(rengine::SceneManager &scenes, rengine::Engine &engine) override
        {
            bool const down = engine.getModule<rengine::InputManager>().isKeyDown(_key);

            if (!down)
                _released = true;
            else if (_released)
                scenes.emit(_outcome);
        }

    private:
        Key _key;
        std::string _outcome;
        bool _released = false;

        static Key parseKey(std::string const &name)
        {
            static std::unordered_map<std::string, Key> const keys = {
                {"Space", Key::Space},
                {"Enter", Key::Enter},
                {"Escape", Key::Escape},
            };
            auto const it = keys.find(name);
            if (it == keys.end())
                throw std::invalid_argument("waitKey: unknown key \"" + name + "\"");
            return it->second;
        }
    };
}

#endif /* !BLOCKBREAK_WAITKEYBEHAVIOR_HPP_ */
