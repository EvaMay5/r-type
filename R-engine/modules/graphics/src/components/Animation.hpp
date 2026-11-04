/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Animation.hpp
*/

#ifndef ANIMATION_HPP_
#define ANIMATION_HPP_

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Clock.hpp>

namespace rengine {
    struct AnimationClip
    {
        std::vector<sf::IntRect> frames;
        int frameDuration = 100;
        bool loop = true;
        std::optional<std::reference_wrapper<const sf::Texture>> texture = std::nullopt;

        AnimationClip(std::vector<sf::IntRect> frames, int frameDuration, bool loop = true) :
            frames(std::move(frames)),
            frameDuration(frameDuration),
            loop(loop)
        {}
        AnimationClip(int x, int y, int w, int h, int count, int frameDuration, bool loop = true) :
            frameDuration(frameDuration),
            loop(loop)
        {
            for (int i = 0; i < count; ++i) {
                frames.emplace_back(sf::Vector2i{x + i * w, y}, sf::Vector2i{w, h});
            }
        };
        AnimationClip(int w, int h, std::vector<sf::Vector2i> const &cells, int frameDuration,
                      bool loop = true) :
            frameDuration(frameDuration),
            loop(loop)
        {
            for (auto const &cell : cells) {
                frames.emplace_back(sf::Vector2i{cell.x * w, cell.y * h}, sf::Vector2i{w, h});
            }
        };
    };

    using AnimationSet = std::unordered_map<std::string, AnimationClip>;

    struct Animation
    {
        std::shared_ptr<const AnimationSet> set;
        std::string current;
        std::size_t frame = 0;
        bool finished = false;
        sf::Clock clock;

        Animation(std::shared_ptr<const AnimationSet> set, std::string initial) :
            set(std::move(set)),
            current(std::move(initial))
        {}
    };
}

#endif /* !ANIMATION_HPP_ */
