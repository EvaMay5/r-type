/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-2
** File description:
** ColorBlindFilter
*/

#include "ColorBlindFilter.hpp"
#include <iostream>


void rengine::ColorBlindFilter::init(sf::RenderWindow &window)
{
    if (sf::Shader::isAvailable() == false) {
        std::cerr << "colorblind filter disabled: shaders not supported" << std::endl;
        return;
    }
    if (!_offscreen.resize(window.getSize())) {
        std::cerr << "colorblind filter disabled: cannot create the render texture" << std::endl;
        return;
    }
    _offscreen.setSmooth(false);
    _offscreen.setView(window.getView());
    if (!_shader.loadFromMemory(SHADER_SOURCE, sf::Shader::Type::Fragment)) {
        std::cerr << "colorblind filter disabled: cannot compile the shader" << std::endl;
        return;
    }
    _ready = true;
    applyUniforms();
}

void rengine::ColorBlindFilter::applyUniforms()
{
    if (!_ready || _mode == ColorBlindMode::None)
        return;
    std::array<float, 9> matrix = PROTANOPIA;
    switch (_mode)
    {
    case ColorBlindMode::PROTANOPIA:
        matrix = PROTANOPIA;
        break;
    case ColorBlindMode::DEUTERANOPIA:
        matrix = DEUTERANOPIA;
        break;
    case ColorBlindMode::TRITANOPIA:
        matrix = TRITANOPIA;
        break;
    default:
        break;
    }
    _shader.setUniform("simulation", sf::Glsl::Mat3(matrix.data()));
    _shader.setUniform("simulateOnly", _simulate);
    _shader.setUniform("texture", sf::Shader::CurrentTexture);
}

void rengine::ColorBlindFilter::setMode(ColorBlindMode mode, bool simulate)
{
    _mode = mode;
    _simulate = simulate;
    applyUniforms();
}

rengine::ColorBlindMode rengine::ColorBlindFilter::getColorblindMode() const
{
    return _mode;
}

bool rengine::ColorBlindFilter::isActive() const
{
    return (_ready && _mode != ColorBlindMode::None);
}

sf::RenderTarget &rengine::ColorBlindFilter::target()
{
    return _offscreen;
}

void rengine::ColorBlindFilter::present(sf::RenderWindow &window)
{
    _offscreen.display();
    sf::Sprite frame(_offscreen.getTexture());

    window.setView(window.getDefaultView());
    window.clear();
    window.draw(frame, &_shader);
    window.setView(_offscreen.getView());
}


