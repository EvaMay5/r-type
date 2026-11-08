/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-2
** File description:
** ColorblindFilter
*/

#ifndef COLORBLINDFILTER_HPP_
    #define COLORBLINDFILTER_HPP_
#include <array>
#include <string_view>
#include <SFML/Graphics.hpp>
#include "ColorBlindMode.hpp"


namespace rengine {
    class ColorBlindFilter {
        public:
            ColorBlindFilter() = default;
            ~ColorBlindFilter()= default;
            void init(sf::RenderWindow &window);
            void setMode(ColorBlindMode mode, bool simulate = false);
            ColorBlindMode getColorblindMode() const;
            bool isActive() const;
            sf::RenderTarget &target();
            void present(sf::RenderWindow &window);

        protected:
        private:
            void applyUniforms();
            sf::RenderTexture _offscreen;
            sf::Shader _shader;
            ColorBlindMode _mode = ColorBlindMode::None;
            bool _simulate = false;
            bool _ready = false;

            static constexpr std::array<float, 9> PROTANOPIA = {
                0.152286f,  1.052583f,  -0.204868f,
                0.114503f,  0.786281f,  0.099216f,
                -0.003882f, -0.048116f, 1.051998f,
            };
            static constexpr std::array<float, 9> DEUTERANOPIA = {
                0.367322f,  0.860646f, -0.227968f,
                0.280085f,  0.672501f, 0.047413f,
                -0.011820f, 0.042940f, 0.968881f,
            };
            static constexpr std::array<float, 9> TRITANOPIA = {
                1.255528f,  -0.076749f, -0.178779f,
                -0.078411f, 0.930809f,  0.147602f,
                0.004733f,  0.691367f,  0.303900f,
            };

            static constexpr std::string_view SHADER_SOURCE = R"(
                uniform sampler2D texture;
                uniform mat3 simulation;
                uniform bool simulateOnly;

                void main()
                {
                    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
                    vec3 sim = pixel.rgb * simulation;
                    vec3 err = pixel.rgb - sim;
                    vec3 corrected = pixel.rgb + vec3(0.0, 0.7 * err.r + err.g, 0.7 * err.r + err.b);

                    gl_FragColor = vec4(clamp(simulateOnly ? sim : corrected, 0.0, 1.0), pixel.a);
                }
            )";
    };
}

#endif /* !COLORBLINDFILTER_HPP_ */
