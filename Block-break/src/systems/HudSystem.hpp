/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** HudSystem
*/

#ifndef BLOCKBREAK_HUDSYSTEM_HPP_
#define BLOCKBREAK_HUDSYSTEM_HPP_

#include <string>
#include "Engine.hpp"
#include "ISystem.hpp"
#include "Text.hpp"
#include "Hud.hpp"
#include "Session.hpp"

namespace blockbreak {
    class HudSystem : public rengine::ISystem
    {
    public:
        explicit HudSystem(Session const &session) :
            _session(session)
        {}

        void operator()(rengine::Engine &e) override
        {
            auto const &huds = e.getRegistry().getComponents<Hud>();
            auto &texts = e.getRegistry().getComponents<rengine::Text>();

            for (std::size_t i = 0; i < huds.size() && i < texts.size(); ++i) {
                if (!huds[i] || !texts[i])
                    continue;
                std::string str = huds[i]->format;
                replace(str, "{score}", std::to_string(_session.score));
                replace(str, "{lives}", std::to_string(_session.lives));
                texts[i]->str = std::move(str);
            }
        }

    private:
        Session const &_session;

        static void replace(std::string &str, std::string const &key, std::string const &value)
        {
            for (auto pos = str.find(key); pos != std::string::npos;
                 pos = str.find(key, pos + value.size()))
                str.replace(pos, key.size(), value);
        }
    };
}

#endif /* !BLOCKBREAK_HUDSYSTEM_HPP_ */
