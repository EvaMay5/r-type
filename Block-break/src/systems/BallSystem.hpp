/*
** EPITECH PROJECT, 2026
** block-break
** File description:
** BallSystem
*/

#ifndef BLOCKBREAK_BALLSYSTEM_HPP_
#define BLOCKBREAK_BALLSYSTEM_HPP_

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>
#include "CollisionEvent.hpp"
#include "Engine.hpp"
#include "HitBox.hpp"
#include "ISystem.hpp"
#include "InputManager.hpp"
#include "ResourceManager.hpp"
#include "SoundManager.hpp"
#include "Transform.hpp"
#include "Velocity.hpp"
#include "Ball.hpp"
#include "Brick.hpp"
#include "Config.hpp"
#include "Paddle.hpp"
#include "Session.hpp"

namespace blockbreak {
    // Bounces the ball off the walls, the paddle and the bricks. The engine's CollisionSystem
    // finds the contacts (CollisionEvent); its LifeSystem already took the brick's hit point.
    class BallSystem : public rengine::ISystem
    {
    public:
        BallSystem(rengine::Engine &e, Session &session) :
            _session(session),
            _hitSound(e.getModule<rengine::ResourceManager>().loadSound(HIT_SOUND))
        {
            e.getEventBus().subscribe<rengine::CollisionEvent>(
                [this](rengine::CollisionEvent const &event) {
                    _contacts.emplace_back(event.e1, event.e2);
                });
        }

        void operator()(rengine::Engine &e) override
        {
            using Key = rengine::InputManager::Key;
            auto &r = e.getRegistry();
            auto &balls = r.getComponents<Ball>();
            auto const &input = e.getModule<rengine::InputManager>();
            bool const launchDown = input.isKeyDown(Key::Space) || input.isKeyDown(Key::Up);

            // On the press only: holding the key that started the level does not launch.
            _launchPressed = launchDown && !_launchWasDown;
            _launchWasDown = launchDown;

            for (std::size_t i = 0; i < balls.size(); ++i) {
                if (!balls[i] || !has<rengine::Transform>(r, i) || !has<rengine::Velocity>(r, i) ||
                    !has<rengine::HitBox>(r, i))
                    continue;
                if (balls[i]->stuck)
                    holdOnPaddle(e, i, *balls[i]);
                else
                    move(e, i, *balls[i]);
            }
            _contacts.clear();
        }

    private:
        Session &_session;
        rengine::SoundId _hitSound;
        std::vector<std::pair<std::size_t, std::size_t>> _contacts;
        bool _launchWasDown = true;
        bool _launchPressed = false;

        template <class C>
        static bool has(rengine::Registry &r, std::size_t i)
        {
            auto const &array = r.getComponents<C>();
            return i < array.size() && array[i].has_value();
        }

        template <class C>
        static C &get(rengine::Registry &r, std::size_t i)
        {
            return *r.getComponents<C>()[i];
        }

        static rengine::FloatRect bounds(rengine::Registry &r, std::size_t i)
        {
            return get<rengine::HitBox>(r, i).boundsAt(get<rengine::Transform>(r, i).position);
        }

        static float centerX(rengine::FloatRect const &b) { return b.left() + b.size.x / 2.f; }
        static float centerY(rengine::FloatRect const &b) { return b.top() + b.size.y / 2.f; }

        static std::optional<std::size_t> findPaddle(rengine::Registry &r)
        {
            auto const &paddles = r.getComponents<Paddle>();

            for (std::size_t i = 0; i < paddles.size(); ++i)
                if (paddles[i] && has<rengine::Transform>(r, i) && has<rengine::HitBox>(r, i))
                    return i;
            return std::nullopt;
        }

        void playHit(rengine::Engine &e, float pitch)
        {
            e.getModule<rengine::SoundManager>().play(
                {.sound = _hitSound, .volume = 60.f, .pitch = pitch});
        }

        // Sets the velocity to `speed` at `angle` degrees from straight up.
        static void launchAt(rengine::Velocity &velocity, float speed, float angle)
        {
            float const rad = angle * std::numbers::pi_v<float> / 180.f;

            velocity.x = speed * std::sin(rad);
            velocity.y = -speed * std::cos(rad);
        }

        void holdOnPaddle(rengine::Engine &e, std::size_t ball, Ball &state)
        {
            auto &r = e.getRegistry();
            auto const paddle = findPaddle(r);
            auto &velocity = get<rengine::Velocity>(r, ball);

            velocity = {0.f, 0.f};
            if (!paddle)
                return;
            auto const p = bounds(r, *paddle);
            auto const &box = get<rengine::HitBox>(r, ball);
            get<rengine::Transform>(r, ball).position = {centerX(p) - box.size.x / 2.f -
                                                             box.offset.x,
                                                         p.top() - box.size.y - box.offset.y - 1.f};

            if (_launchPressed) {
                state.stuck = false;
                state.speed = state.baseSpeed;
                launchAt(velocity, state.speed, 20.f);
            }
        }

        void move(rengine::Engine &e, std::size_t ball, Ball &state)
        {
            auto &r = e.getRegistry();

            bounceOnWalls(e, ball);
            for (auto const &[a, b] : _contacts) {
                if (a != ball && b != ball)
                    continue;
                std::size_t const other = a == ball ? b : a;
                if (!has<rengine::Transform>(r, other) || !has<rengine::HitBox>(r, other))
                    continue;
                if (has<Paddle>(r, other))
                    bounceOnPaddle(e, ball, other, state);
                else if (has<Brick>(r, other))
                    bounceOnBrick(e, ball, other, state);
            }
            if (bounds(r, ball).top() > WORLD_HEIGHT) {
                --_session.lives;
                state.stuck = true;
            }
        }

        void bounceOnWalls(rengine::Engine &e, std::size_t ball)
        {
            auto &r = e.getRegistry();
            auto const b = bounds(r, ball);
            auto &position = get<rengine::Transform>(r, ball).position;
            auto &velocity = get<rengine::Velocity>(r, ball);
            bool bounced = false;

            if (b.left() < 0.f && velocity.x < 0.f) {
                position.x -= b.left();
                velocity.x = -velocity.x;
                bounced = true;
            } else if (b.right() > WORLD_WIDTH && velocity.x > 0.f) {
                position.x -= b.right() - WORLD_WIDTH;
                velocity.x = -velocity.x;
                bounced = true;
            }
            if (b.top() < PLAYFIELD_TOP && velocity.y < 0.f) {
                position.y += PLAYFIELD_TOP - b.top();
                velocity.y = -velocity.y;
                bounced = true;
            }
            if (bounced)
                playHit(e, 0.8f);
        }

        // The further from the center it lands, the wider the angle: the player aims with it.
        void bounceOnPaddle(rengine::Engine &e, std::size_t ball, std::size_t paddle,
                            Ball const &state)
        {
            auto &r = e.getRegistry();
            auto &velocity = get<rengine::Velocity>(r, ball);
            if (velocity.y <= 0.f)
                return;
            auto const b = bounds(r, ball);
            auto const p = bounds(r, paddle);
            float const offset =
                std::clamp((centerX(b) - centerX(p)) / (p.size.x / 2.f), -1.f, 1.f);

            launchAt(velocity, state.speed, offset * MAX_BOUNCE_ANGLE);
            get<rengine::Transform>(r, ball).position.y -= b.bottom() - p.top();
            playHit(e, 1.f);
        }

        // Bounces along the axis it overlaps the least, then pushes the ball out of the brick.
        void bounceOnBrick(rengine::Engine &e, std::size_t ball, std::size_t brick, Ball &state)
        {
            auto &r = e.getRegistry();
            auto &position = get<rengine::Transform>(r, ball).position;
            auto &velocity = get<rengine::Velocity>(r, ball);
            auto const b = bounds(r, ball);
            auto const k = bounds(r, brick);
            float const overlapX = std::min(b.right(), k.right()) - std::max(b.left(), k.left());
            float const overlapY = std::min(b.bottom(), k.bottom()) - std::max(b.top(), k.top());

            if (overlapX <= 0.f || overlapY <= 0.f)
                return;
            if (overlapX < overlapY) {
                float const side = centerX(b) < centerX(k) ? -1.f : 1.f;
                velocity.x = std::abs(velocity.x) * side;
                position.x += overlapX * side;
            } else {
                float const side = centerY(b) < centerY(k) ? -1.f : 1.f;
                velocity.y = std::abs(velocity.y) * side;
                position.y += overlapY * side;
            }
            state.speed = std::min(state.speed + state.speedUp, state.maxSpeed);
            float const length = std::hypot(velocity.x, velocity.y);
            if (length > 0.f) {
                velocity.x *= state.speed / length;
                velocity.y *= state.speed / length;
            }
            playHit(e, 1.4f);
        }
    };
}

#endif /* !BLOCKBREAK_BALLSYSTEM_HPP_ */
