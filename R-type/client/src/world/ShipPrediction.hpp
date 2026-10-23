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
    // Client-side prediction of the local ship: an input moves it on the tick
    // it is sent, without waiting for the server. Each snapshot puts it back
    // where the server has it (after last_input_seq) and replays the inputs
    // the server has not applied yet.
    class ShipPrediction
    {
    public:
        explicit ShipPrediction(rengine::Engine &engine) : _engine(engine) {}

        // The local ship was created from a snapshot: prediction moves it from now on.
        void attach(std::size_t ship);
        void detach() { _ship.reset(); }
        // New game: forgets the ship and the pending inputs.
        void reset();
        std::optional<std::size_t> ship() const { return _ship; }

        // Every tick, with the input just sent. The ship moves this tick
        // through the engine's PositionSystem, as on the server.
        void predict(rtnp::InputFrame const &input);
        // The server has the ship at `position` after the inputs up to `lastInputSeq`.
        void reconcile(rengine::Vector2f position, std::uint32_t lastInputSeq);

    private:
        rengine::Engine &_engine;
        std::optional<std::size_t> _ship;
        std::deque<rtnp::InputFrame> _pending; // sent, not yet applied by the server
    };
}

#endif /* !SHIPPREDICTION_HPP_ */
