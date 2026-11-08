/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** CenterTextSystem
*/

#ifndef BLOCKBREAK_CENTERTEXTSYSTEM_HPP_
#define BLOCKBREAK_CENTERTEXTSYSTEM_HPP_

#include <SFML/Graphics/Text.hpp>
#include "Engine.hpp"
#include "ISystem.hpp"
#include "ResourceManager.hpp"
#include "Text.hpp"
#include "Transform.hpp"
#include "Centered.hpp"
#include "Config.hpp"

namespace blockbreak {
    // The engine draws a Text from its top-left corner: this measures it with its font and
    // moves it so it is centered. Runs each tick, since HUD texts change.
    class CenterTextSystem : public rengine::ISystem
    {
    public:
        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &centered = r.getComponents<Centered>();
            auto const &texts = r.getComponents<rengine::Text>();
            auto &transforms = r.getComponents<rengine::Transform>();
            auto &resources = e.getModule<rengine::ResourceManager>();

            for (std::size_t i = 0;
                 i < centered.size() && i < texts.size() && i < transforms.size(); ++i) {
                if (!centered[i] || !texts[i] || !transforms[i])
                    continue;
                sf::Text const text(resources.getFont(texts[i]->font), texts[i]->str,
                                    static_cast<unsigned int>(texts[i]->size));
                auto const bounds = text.getLocalBounds();
                transforms[i]->position.x = (WORLD_WIDTH - bounds.size.x) / 2.f - bounds.position.x;
            }
        }
    };
}

#endif /* !BLOCKBREAK_CENTERTEXTSYSTEM_HPP_ */
