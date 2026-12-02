#pragma once

#include <SFML/Graphics/Color.hpp>

namespace uiTheme
{
struct Palette
{
    sf::Color background;
    sf::Color card;
    sf::Color cardRaised;
    sf::Color border;
    sf::Color text;
    sf::Color muted;
    sf::Color accent;
    sf::Color accentHover;
    sf::Color accentSoft;
    sf::Color success;
    sf::Color warning;
    sf::Color danger;
};

inline Palette palette(bool dark)
{
    if (dark)
    {
        return {
            {25, 32, 44},       // background
            {37, 47, 63},       // card
            {44, 57, 76},       // raised card
            {64, 78, 99},       // border
            {235, 240, 248},    // text
            {172, 184, 201},    // muted
            {42, 137, 238},     // accent
            {28, 111, 205},    // accent hover
            {34, 77, 127},      // accent soft
            {35, 157, 112},     // success
            {190, 133, 46},     // warning
            {190, 75, 83}       // danger
        };
    }

    return {
        {239, 243, 248},
        {255, 255, 255},
        {247, 249, 252},
        {220, 225, 232},
        {35, 45, 60},
        {105, 116, 132},
        {30, 126, 226},
        {20, 105, 198},
        {224, 238, 255},
        {29, 142, 99},
        {176, 119, 38},
        {190, 65, 75}
    };
}
}
