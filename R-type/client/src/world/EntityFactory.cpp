/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** EntityFactory
*/

#include "EntityFactory.hpp"
#include "ResourceManager.hpp"
#include "SoundManager.hpp"
#include "FixedPoint.hpp"
#include "GameConstants.hpp"
#include "Transform.hpp"
#include "Interpolation.hpp"
#include "NetworkIdentity.hpp"
#include "Sprite.hpp"
#include "ScrollingBackground.hpp"
#include "NetEntity.hpp"
#include "PlayerShip.hpp"

namespace
{
    constexpr int SHIP_IDLE_COLUMN = 2;
    constexpr int FLYER_FRAMES = 8;
}

rtype::EntityFactory::EntityFactory(rengine::Engine &engine) : _engine(engine)
{
    for (std::size_t row = 0; row < SHIP_COLOURS; ++row) {
        int const y = static_cast<int>(row);
        _shipAnimations[row] = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
            {"idle", rengine::AnimationClip(SHIP_FRAME_W, SHIP_FRAME_H, {{SHIP_IDLE_COLUMN, y}}, 0)},
            {"tiltUp", rengine::AnimationClip(SHIP_FRAME_W, SHIP_FRAME_H, {{3, y}, {4, y}}, 300, false)},
            {"tiltDown", rengine::AnimationClip(SHIP_FRAME_W, SHIP_FRAME_H, {{1, y}, {0, y}}, 300, false)},
        });
    }
    _flyerAnimation = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, FLYER_FRAME_W, FLYER_FRAME_H, FLYER_FRAMES, 100)},
    });
}

std::optional<rengine::entity_t> rtype::EntityFactory::create(rtnp::EntityState const &state)
{
    auto &r = _engine.getRegistry();
    auto &res = _engine.getModule<rengine::ResourceManager>();

    switch (state.type) {
        case rtnp::EntityType::PlayerShip: {
            rengine::entity_t e = spawnBase(state, res.getTexture("player.gif"), 2);
            r.addComponent(e, rengine::Animation(_shipAnimations[state.variant % SHIP_COLOURS], "idle"));
            r.addComponent(e, PlayerShip{});
            return e;
        }
        case rtnp::EntityType::PlayerShot: {
            rengine::entity_t e = spawnBase(state, res.getTexture("missile.png"), 1);
            _engine.getModule<rengine::SoundManager>().play({.buffer = res.getSoundBuffer("CMN.BD_00013.wav"), .volume = 20.f, .pitch = 1.2f});
            return e;
        }
        case rtnp::EntityType::Flyer: {
            rengine::entity_t e = spawnBase(state, res.getTexture("enemy.gif"), 1);
            r.addComponent(e, rengine::Animation(_flyerAnimation, "fly"));
            return e;
        }
        default:
            return std::nullopt;
    }
}

void rtype::EntityFactory::createBackground()
{
    auto &r = _engine.getRegistry();
    auto &texture = _engine.getModule<rengine::ResourceManager>().getTexture("background.png");

    texture.setRepeated(true);
    float const scale = _engine.getConfig().worldSize.y / static_cast<float>(texture.getSize().y);
    rengine::entity_t background = r.spawnEntity();
    r.addComponent(background, rengine::Sprite(texture, -10));
    r.addComponent(background, rengine::Transform(0, 0, 0, scale));
    r.addComponent(background, rengine::ScrollingBackground(20));
}

rengine::entity_t rtype::EntityFactory::spawnBase(rtnp::EntityState const &state, const sf::Texture &texture, int zIndex)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::Sprite(texture, zIndex));
    rengine::Vector2f const position{rtnp::fromPos(state.x), rtnp::fromPos(state.y)};
    r.addComponent(e, rengine::Transform(position.x, position.y, 0, SPRITE_SCALE));
    r.addComponent(e, rengine::Interpolation(position, 0.f));
    r.addComponent(e, rengine::NetworkIdentity(state.entityId, static_cast<std::uint8_t>(state.type)));
    r.addComponent(e, NetEntity{.flags = state.flags});
    return e;
}
