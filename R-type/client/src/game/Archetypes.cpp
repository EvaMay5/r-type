/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Archetypes
*/

#include <memory>
#include "Archetypes.hpp"
#include "Animation.hpp"
#include "PlayerShip.hpp"
#include "Shared.hpp"
#include "Sprite.hpp"

void rtype::registerArchetypes(rengine::Engine &engine)
{
    auto &replication = engine.getReplication();
    auto &resources = engine.getResourceManager();

    // player.gif: 5 columns of tilt frames, one row per ship color.
    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    std::array<std::shared_ptr<const rengine::AnimationSet>, MAX_PLAYERS> shipAnimations;
    for (int row = 0; row < static_cast<int>(MAX_PLAYERS); ++row) {
        shipAnimations[row] = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
            {"idle", rengine::AnimationClip(SHIP_W, SHIP_H, {{2, row}}, 0)},
            {"tiltUp", rengine::AnimationClip(SHIP_W, SHIP_H, {{3, row}, {4, row}}, 150, false)},
            {"tiltDown", rengine::AnimationClip(SHIP_W, SHIP_H, {{1, row}, {0, row}}, 150, false)},
        });
    }
    replication.addArchetype(archetype::Ship, [&resources, shipAnimations](rengine::Engine &e, rengine::entity_t ship) {
        auto &r = e.getRegistry();
        auto const &slots = r.getComponents<PlayerSlot>();
        std::uint8_t const slot = ship < slots.size() && slots[ship] ? slots[ship]->slot % MAX_PLAYERS : 0;
        r.addComponent(ship, rengine::Sprite(resources.getTexture("player.gif"), 1));
        r.addComponent(ship, rengine::Animation(shipAnimations[slot], "idle"));
        r.addComponent(ship, PlayerShip{});
    });

    auto &shootSound = resources.getSoundBuffer("CMN.BD_00013.wav");
    replication.addArchetype(archetype::PlayerMissile, [&resources, &shootSound](rengine::Engine &e, rengine::entity_t missile) {
        e.getRegistry().addComponent(missile, rengine::Sprite(resources.getTexture("missile.png")));
        e.getSoundManager().play({.buffer = shootSound, .volume = 20.f, .pitch = 1.2f});
    });

    auto enemyAnimations = std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    });
    replication.addArchetype(archetype::Enemy, [&resources, enemyAnimations](rengine::Engine &e, rengine::entity_t enemy) {
        auto &r = e.getRegistry();
        r.addComponent(enemy, rengine::Sprite(resources.getTexture("enemy.gif")));
        r.addComponent(enemy, rengine::Animation(enemyAnimations, "fly"));
    });

    replication.addArchetype(archetype::EnemyMissile, [&resources](rengine::Engine &e, rengine::entity_t missile) {
        e.getRegistry().addComponent(missile, rengine::Sprite(resources.getTexture("missile.png")));
    });
}
