/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipPrediction
*/

#include "ShipPrediction.hpp"
#include "Movement.hpp"
#include "Interpolation.hpp"

void rtype::ShipPrediction::attach(std::size_t ship, rengine::Vector2f position)
{
    _ship = ship;
    _predicted = position;
}

void rtype::ShipPrediction::reset()
{
    _ship.reset();
    _pending.clear();
}

void rtype::ShipPrediction::predict(rtnp::InputFrame const &input)
{
    _pending.push_back(input);
    if (_pending.size() > rtnp::MAX_INPUT_AHEAD)
        _pending.pop_front();
    if (!_ship)
        return;
    _predicted = applyMove(_predicted, input.buttons);
    moveShip(_predicted);
}

void rtype::ShipPrediction::reconcile(rengine::Vector2f position, std::uint32_t lastInputSeq)
{
    while (!_pending.empty() && _pending.front().inputSeq <= lastInputSeq)
        _pending.pop_front();
    if (!_ship)
        return;
    for (auto const &input : _pending)
        position = applyMove(position, input.buttons);
    if (position == _predicted)
        return;
    _predicted = position;
    moveShip(position);
}

void rtype::ShipPrediction::moveShip(rengine::Vector2f position)
{
    auto &interpolations = _engine.getRegistry().getComponents<rengine::Interpolation>();

    if (*_ship < interpolations.size() && interpolations[*_ship])
        interpolations[*_ship]->retarget(interpolations[*_ship]->to, position);
}
