/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipPrediction
*/

#include "ShipPrediction.hpp"
#include "GameConstants.hpp"
#include "ShipMovement.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "HitBox.hpp"
#include "KeepInWindow.hpp"

void rtype::ShipPrediction::attach(std::size_t ship)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t const e = r.entityFromIndex(ship);

    // Same bounds as the server's ship, so PositionSystem clamps it the same way.
    r.addComponent(e, rengine::HitBox(SHIP_W, SHIP_H));
    r.addComponent(e, rengine::KeepInWindow());
    r.addComponent(e, rengine::Velocity());
    _ship = ship;
}

void rtype::ShipPrediction::reset()
{
    _ship.reset();
    _pending.clear();
}

void rtype::ShipPrediction::predict(rtnp::InputFrame const &input)
{
    _pending.push_back(input);
    // The server rejects inputs more than MAX_INPUT_AHEAD past the last applied one.
    if (_pending.size() > rtnp::MAX_INPUT_AHEAD)
        _pending.pop_front();
    if (!_ship)
        return;
    auto &velocities = _engine.getRegistry().getComponents<rengine::Velocity>();
    if (*_ship < velocities.size() && velocities[*_ship]) {
        rengine::Vector2f const velocity = shipDirection(input.buttons) * SHIP_SPEED;
        *velocities[*_ship] = rengine::Velocity(velocity.x, velocity.y);
    }
}

void rtype::ShipPrediction::reconcile(rengine::Vector2f position, std::uint32_t lastInputSeq)
{
    while (!_pending.empty() && _pending.front().inputSeq <= lastInputSeq)
        _pending.pop_front();
    if (!_ship)
        return;
    // The pending inputs already moved the ship locally: replay them from the server position.
    for (auto const &input : _pending)
        position = moveShip(position, input.buttons);
    auto &transforms = _engine.getRegistry().getComponents<rengine::Transform>();
    if (*_ship < transforms.size() && transforms[*_ship])
        transforms[*_ship]->position = position;
}
