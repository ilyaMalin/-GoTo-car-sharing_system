#pragma once

#include "roundedRectangle.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Window/Event.hpp>
#include <cstddef>
#include <cstdint>
#include <string>

enum class NotifyType
{
    Error,
    Success,
    Info
};

class outBox
{
private:
    roundedRectangle _shadow;
    roundedRectangle _card;
    roundedRectangle _leftAccent;
    sf::CircleShape _statusDot;

    sf::Text _titleText;
    sf::Text _messageText;

    sf::RectangleShape _closeLine1;
    sf::RectangleShape _closeLine2;

    sf::Clock _clock;
    sf::Clock _dismissClock;

    sf::Vector2f _basePosition{};
    sf::Vector2f _cardSize{};

    float _duration = 3.5f;
    float _fadeDuration = 0.45f;
    float _entranceDuration = 0.18f;
    float _dismissDuration = 0.16f;

    std::uint8_t _alpha = 0;
    std::uint8_t _dismissStartAlpha = 255;
    bool _visible = false;
    bool _dismissing = false;
    std::string _language = "ru";

    sf::Color _baseCardColor{255, 255, 255, 255};
    sf::Color _baseOutlineColor{226, 232, 240, 255};
    sf::Color _baseAccentColor{220, 70, 82, 255};
    sf::Color _baseTitleColor{30, 41, 59, 255};
    sf::Color _baseMessageColor{71, 85, 105, 255};
    sf::Color _baseHintColor{148, 163, 184, 255};

    void applyAlpha(std::uint8_t);
    void updateLayout(float);
    static std::string wrapUtf8(const std::string &, std::size_t);

    bool _darkTheme = false;

public:
    explicit outBox(const sf::Font &, sf::Vector2f = {800.f, 1200.f}, sf::Vector2f = {540.f, 118.f});

    void setDarkTheme(bool dark) { _darkTheme = dark; }
    void setLanguage(const std::string &language) { _language = language; }
    void show(const std::string &, NotifyType = NotifyType::Error, float = 3.5f, float = 0.45f);

    void hide();
    bool isVisible() const { return _visible; }

    bool handleEvent(const sf::Event &, const sf::RenderWindow &);
    void update();
    void draw(sf::RenderWindow &) const;
};
