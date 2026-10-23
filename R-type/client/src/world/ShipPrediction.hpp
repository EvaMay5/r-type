/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ShipPrediction
*/

#ifndef SHIPPREDICTION_HPP_
#define SHIPPREDICTION_HPP_

#include <cstdint>
#include <deque>
#include <optional>
#include "Engine.hpp"
#include "Messages.hpp"
#include "Vector2.hpp"

namespace rtype
{
    class ShipPrediction
    {
    public:
        explicit ShipPrediction(rengine::Engine &engine) : _engine(engine) {}

        void attach(std::size_t ship, rengine::Vector2f position);
        void detach() { _ship.reset(); }
        void reset();
        std::optional<std::size_t> ship() const { return _ship; }

        void predict(rtnp::InputFrame const &input);
        void reconcile(rengine::Vector2f position, std::uint32_t lastInputSeq);

    private:
        rengine::Engine &_engine;
        std::optional<std::size_t> _ship;
        rengine::Vector2f _predicted;
        std::deque<rtnp::InputFrame> _pending; // sent, not yet applied by the server

        void moveShip(rengine::Vector2f position);
    };
}

#endif /* !SHIPPREDICTION_HPP_ */
