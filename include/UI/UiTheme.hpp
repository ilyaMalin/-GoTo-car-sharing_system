#pragma once

#include "roundedRectangle.hpp"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cstdint>
#include <string>

namespace uiTheme
{
constexpr float ViewWidth = 1100.f;
constexpr float ViewHeight = 820.f;
constexpr float SidebarWidth = 248.f;
constexpr float ContentLeft = SidebarWidth + 36.f;
constexpr float ContentWidth = ViewWidth - ContentLeft - 36.f; // 780.f
constexpr float ContentTop = 32.f;

struct Palette
{
    sf::Color background;
    sf::Color sidebar;
    sf::Color card;
    sf::Color cardRaised;
    sf::Color inputBg;
    sf::Color border;
    sf::Color borderFocus;
    sf::Color text;
    sf::Color muted;
    sf::Color subtle;
    sf::Color accent;
    sf::Color accentHover;
    sf::Color accentSoft;
    sf::Color accentText;
    sf::Color success;
    sf::Color successSoft;
    sf::Color warning;
    sf::Color warningSoft;
    sf::Color danger;
    sf::Color dangerSoft;
    sf::Color shadow;
};

inline Palette palette(bool dark)
{
    if (dark)
    {
        return {
            {11, 17, 32},        // background (#0B1120)
            {15, 23, 42},        // sidebar (#0F172A)
            {22, 32, 50},        // card (#162032)
            {30, 41, 59},        // cardRaised (#1E293B)
            {15, 23, 42},        // inputBg (#0F172A)
            {44, 58, 82},        // border (#2C3A52)
            {59, 130, 246},      // borderFocus (#3B82F6)
            {248, 250, 252},     // text (#F8FAFC)
            {148, 163, 184},     // muted (#94A3B8)
            {100, 116, 139},     // subtle (#64748B)
            {59, 130, 246},      // accent (#3B82F6)
            {37, 99, 235},       // accentHover (#2563EB)
            {30, 58, 108},       // accentSoft
            {255, 255, 255},     // accentText
            {16, 185, 129},      // success (#10B981)
            {16, 62, 52},        // successSoft
            {245, 158, 11},      // warning (#F59E0B)
            {69, 46, 18},        // warningSoft
            {239, 68, 68},       // danger (#EF4444)
            {74, 29, 36},        // dangerSoft
            {0, 0, 0, 58}        // shadow
        };
    }

    return {
        {244, 246, 251},     // background (#F4F6FB)
        {255, 255, 255},     // sidebar (#FFFFFF)
        {255, 255, 255},     // card (#FFFFFF)
        {248, 250, 252},     // cardRaised (#F8FAFC)
        {248, 250, 252},     // inputBg (#F8FAFC)
        {226, 232, 240},     // border (#E2E8F0)
        {37, 99, 235},       // borderFocus (#2563EB)
        {15, 23, 42},        // text (#0F172A)
        {100, 116, 139},     // muted (#64748B)
        {148, 163, 184},     // subtle (#94A3B8)
        {37, 99, 235},       // accent (#2563EB)
        {29, 78, 216},       // accentHover (#1D4ED8)
        {239, 246, 255},     // accentSoft (#EFF6FF)
        {255, 255, 255},     // accentText
        {16, 185, 129},      // success (#10B981)
        {236, 253, 245},     // successSoft (#ECFDF5)
        {217, 119, 6},       // warning (#D97706)
        {254, 243, 199},     // warningSoft (#FEF3C7)
        {220, 38, 38},       // danger (#DC2626)
        {254, 242, 242},     // dangerSoft (#FEF2F2)
        {15, 23, 42, 16}     // shadow
    };
}

inline sf::String utf8(const std::string &text)
{
    return sf::String::fromUtf8(text.begin(), text.end());
}

inline sf::Color lerpColor(sf::Color a, sf::Color b, float t)
{
    const float clamped = std::clamp(t, 0.f, 1.f);
    auto mix = [clamped](std::uint8_t c1, std::uint8_t c2) -> std::uint8_t
    {
        return static_cast<std::uint8_t>(
            static_cast<float>(c1) + (static_cast<float>(c2) - static_cast<float>(c1)) * clamped);
    };
    return {mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a)};
}

inline sf::Vector2f mousePos(const sf::RenderWindow &window)
{
    return window.mapPixelToCoords(sf::Mouse::getPosition(window));
}

inline bool isHovered(const sf::RenderWindow &window, sf::FloatRect bounds)
{
    return bounds.contains(mousePos(window));
}

inline void drawShadowedCard(
    sf::RenderWindow &window,
    sf::Vector2f pos,
    sf::Vector2f size,
    float radius,
    sf::Color fill,
    sf::Color border,
    float borderThickness = 1.f,
    sf::Color shadowColor = {15, 23, 42, 16})
{
    if (shadowColor.a > 0)
    {
        for (int layer = 2; layer >= 1; --layer)
        {
            const float spread = static_cast<float>(layer) * 2.5f;
            const float offsetY = static_cast<float>(layer) * 2.5f;
            roundedRectangle shadow({size.x + spread * 2.f, size.y + spread * 2.f}, radius + spread * 0.5f);
            shadow.setPosition({pos.x - spread, pos.y - spread + offsetY});
            sf::Color c = shadowColor;
            c.a = static_cast<std::uint8_t>(shadowColor.a / layer);
            shadow.setFillColor(c);
            window.draw(shadow);
        }
    }

    roundedRectangle card(size, radius);
    card.setPosition(pos);
    card.setFillColor(fill);
    if (borderThickness > 0.f)
    {
        card.setOutlineThickness(borderThickness);
        card.setOutlineColor(border);
    }
    window.draw(card);
}

inline float drawPill(
    sf::RenderWindow &window,
    const sf::Font &font,
    sf::Vector2f pos,
    const sf::String &label,
    unsigned int charSize,
    sf::Color bg,
    sf::Color fg,
    float padX = 12.f,
    float padY = 6.f)
{
    sf::Text text(font, label, charSize);
    text.setFillColor(fg);
    const sf::FloatRect bounds = text.getLocalBounds();
    const float pillWidth = bounds.size.x + padX * 2.f;
    const float pillHeight = static_cast<float>(charSize) + padY * 2.f;

    roundedRectangle pill({pillWidth, pillHeight}, pillHeight * 0.5f);
    pill.setPosition(pos);
    pill.setFillColor(bg);
    window.draw(pill);

    text.setPosition({
        pos.x + padX - bounds.position.x,
        pos.y + (pillHeight - bounds.size.y) * 0.5f - bounds.position.y
    });
    window.draw(text);
    return pillWidth;
}

inline void centerTextInRect(sf::Text &text, sf::FloatRect rect)
{
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setPosition({
        rect.position.x + (rect.size.x - bounds.size.x) * 0.5f - bounds.position.x,
        rect.position.y + (rect.size.y - bounds.size.y) * 0.5f - bounds.position.y
    });
}
} // namespace uiTheme
