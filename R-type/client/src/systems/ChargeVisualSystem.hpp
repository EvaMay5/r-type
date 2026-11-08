/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ChargeVisualSystem
*/

#ifndef CHARGEVISUALSYSTEM_HPP_
#define CHARGEVISUALSYSTEM_HPP_

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include "Animation.hpp"
#include "AnimationSystem.hpp"
#include "Charge.hpp"
#include "ChargeVisual.hpp"
#include "Engine.hpp"
#include "Interpolation.hpp"
#include "ISystem.hpp"
#include "PlayerShip.hpp"
#include "ResourceId.hpp"
#include "Sprite.hpp"
#include "Transform.hpp"

namespace rtype {
    // Shows converging particles in front of charging ships and picks the beam frames
    // matching each charged missile's level.
    class ChargeVisualSystem : public rengine::ISystem
    {
    public:
        static constexpr float GLOW_OFFSET_X = 20.f;
        static constexpr float GLOW_OFFSET_Y = -7.f;
        static constexpr float GLOW_BASE_SCALE = 0.5f;
        static constexpr float GLOW_SCALE_PER_LEVEL = 0.1f;
        static constexpr int GLOW_Z = 3;

        ChargeVisualSystem(rengine::TextureId texture,
                           std::shared_ptr<const rengine::AnimationSet> glowAnimations) :
            _texture(texture),
            _glowAnimations(std::move(glowAnimations))
        {}
        ~ChargeVisualSystem() = default;

        static std::string beamClip(std::uint8_t level)
        {
            return "lvl" + std::to_string(std::clamp<std::uint8_t>(level, 1, charge::MAX_LEVEL));
        }

        void operator()(rengine::Engine &e) override
        {
            auto &r = e.getRegistry();
            auto const &levels = r.getComponents<ChargeLevel>();
            auto const &ships = r.getComponents<PlayerShip>();
            auto &animations = r.getComponents<rengine::Animation>();

            dropDeadGlows(e);
            for (std::size_t i = 0; i < levels.size(); ++i) {
                if (!levels[i])
                    continue;
                bool const isShip = i < ships.size() && ships[i];
                if (!isShip && i < animations.size() && animations[i])
                    rengine::AnimationSystem::play(*animations[i], beamClip(levels[i]->level));
                if (isShip && levels[i]->level > 0)
                    updateGlow(e, i, levels[i]->level);
            }
        }

    private:
        rengine::TextureId _texture;
        std::shared_ptr<const rengine::AnimationSet> _glowAnimations;
        std::unordered_map<std::size_t, std::size_t> _glows; // ship index -> glow index

        // Kills glows whose ship stopped charging or died, and forgets glows killed elsewhere
        // (e.g. on scene change) so a reused index is never moved around.
        void dropDeadGlows(rengine::Engine &e)
        {
            auto &r = e.getRegistry();
            auto const &levels = r.getComponents<ChargeLevel>();
            auto const &ships = r.getComponents<PlayerShip>();
            auto const &tags = r.getComponents<ChargeGlow>();

            for (auto it = _glows.begin(); it != _glows.end();) {
                auto const [ship, glow] = *it;
                bool const glowAlive = glow < tags.size() && tags[glow];
                bool const charging = ship < ships.size() && ships[ship] && ship < levels.size() &&
                                      levels[ship] && levels[ship]->level > 0;
                if (glowAlive && charging) {
                    ++it;
                    continue;
                }
                if (glowAlive)
                    r.killEntity(r.entityFromIndex(glow));
                it = _glows.erase(it);
            }
        }

        void updateGlow(rengine::Engine &e, std::size_t ship, std::uint8_t level)
        {
            auto &r = e.getRegistry();
            auto const &moves = r.getComponents<rengine::Interpolation>();
            auto const &shipTransforms = r.getComponents<rengine::Transform>();

            if (ship >= shipTransforms.size() || !shipTransforms[ship])
                return;
            rengine::Vector2f const shipPos = ship < moves.size() && moves[ship]
                                                  ? moves[ship]->to
                                                  : shipTransforms[ship]->position;
            auto found = _glows.find(ship);
            if (found == _glows.end()) {
                rengine::entity_t glow = r.spawnEntity();
                r.addComponent(glow, rengine::Transform());
                r.addComponent(glow, rengine::Sprite(_texture, GLOW_Z));
                r.addComponent(glow, rengine::Animation(_glowAnimations, "charge"));
                r.addComponent(glow, ChargeGlow{});
                found = _glows.emplace(ship, glow).first;
            }
            auto &transforms = r.getComponents<rengine::Transform>();
            auto &transform = transforms[found->second];
            if (!transform)
                return;
            float const scale = GLOW_BASE_SCALE + GLOW_SCALE_PER_LEVEL * level;
            transform->scale = {scale, scale};
            // Keep the (scaled) 32x32 frame centered on the ship's nose.
            float const half = 16.f * scale;
            transform->position = {shipPos.x + GLOW_OFFSET_X + 16.f - half,
                                   shipPos.y + GLOW_OFFSET_Y + 16.f - half};
        }
    };
}

#endif /* !CHARGEVISUALSYSTEM_HPP_ */
