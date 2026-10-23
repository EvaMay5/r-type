/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** SnapshotSystem
*/

#ifndef SNAPSHOTSYSTEM_HPP_
#define SNAPSHOTSYSTEM_HPP_

#include <algorithm>
#include <utility>
#include <vector>
#include "ISystem.hpp"
#include "Engine.hpp"
#include "Game.hpp"
#include "FixedPoint.hpp"
#include "Messages.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Life.hpp"
#include "Invinsible.hpp"

namespace rtype
{
    // PostUpdate: the positions sent include the inputs applied this tick,
    // so last_input_seq matches them (client prediction relies on it).
    class SnapshotSystem : public rengine::ISystem
    {
    public:
        SnapshotSystem(Game &game) : _game(game) {}
        ~SnapshotSystem() = default;

        void operator()(rengine::Engine &e) override
        {
            if (!_game.isRunning() || _game.tick() % (rtnp::TICK_RATE / rtnp::SNAPSHOT_RATE) != 0)
                return;
            auto const states = collect(e);

            for (auto const &player : _game.players()) {
                if (!player || player->left)
                    continue;
                // The local ship goes first, so it is always in part 0.
                std::vector<rtnp::EntityState> ordered;
                ordered.reserve(states.size());
                for (auto const &[index, state] : states) {
                    if (player->ship && index == *player->ship)
                        ordered.insert(ordered.begin(), state);
                    else
                        ordered.push_back(state);
                }
                std::size_t const perPart = rtnp::SNAPSHOT_ENTITIES_PER_PART;
                std::size_t const partCount = std::max<std::size_t>(1, (ordered.size() + perPart - 1) / perPart);
                for (std::size_t part = 0; part < partCount; ++part) {
                    auto const first = ordered.begin() + static_cast<std::ptrdiff_t>(std::min(ordered.size(), part * perPart));
                    auto const last = ordered.begin() + static_cast<std::ptrdiff_t>(std::min(ordered.size(), (part + 1) * perPart));
                    _game.sendTo(player->slot, rtnp::WorldSnapshot{
                        .serverTick = static_cast<std::uint32_t>(e.getTick()),
                        .lastInputSeq = _game.lastInputSeq(*player),
                        .part = static_cast<std::uint8_t>(part),
                        .partCount = static_cast<std::uint8_t>(partCount),
                        .entities = std::vector<rtnp::EntityState>(first, last)});
                }
            }
        }

    private:
        Game &_game;

        static std::vector<std::pair<std::size_t, rtnp::EntityState>> collect(rengine::Engine &e)
        {
            auto &r = e.getRegistry();
            auto const &ids = r.getComponents<rengine::NetworkIdentity>();
            auto const &transforms = r.getComponents<rengine::Transform>();
            auto const &velocities = r.getComponents<rengine::Velocity>();
            auto const &lives = r.getComponents<rengine::Life>();
            auto const &invincibles = r.getComponents<rengine::Invinsible>();
            auto const &ships = r.getComponents<PlayerShip>();
            std::vector<std::pair<std::size_t, rtnp::EntityState>> states;

            for (std::size_t i = 0; i < ids.size() && i < transforms.size(); ++i) {
                if (!ids[i] || !transforms[i])
                    continue;
                rtnp::EntityState s;
                s.entityId = ids[i]->netId;
                s.type = static_cast<rtnp::EntityType>(ids[i]->type);
                // Ships are coloured by slot.
                s.variant = (i < ships.size() && ships[i]) ? ships[i]->slot : 0;
                s.flags = (i < invincibles.size() && invincibles[i]) ? rtnp::EntityFlags::INVULNERABLE : 0;
                s.hp = (i < lives.size() && lives[i]) ? static_cast<std::uint8_t>(std::clamp(lives[i]->currentLife, 0, 255)) : 0;
                s.x = rtnp::toPos(transforms[i]->position.x);
                s.y = rtnp::toPos(transforms[i]->position.y);
                if (i < velocities.size() && velocities[i]) {
                    s.vx = rtnp::toVel(velocities[i]->x);
                    s.vy = rtnp::toVel(velocities[i]->y);
                }
                states.emplace_back(i, s);
                if (states.size() == rtnp::SNAPSHOT_MAX_ENTITIES)
                    break;
            }
            return states;
        }
    };
}

#endif /* !SNAPSHOTSYSTEM_HPP_ */
