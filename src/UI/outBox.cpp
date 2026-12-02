#include "outBox.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <utility>

namespace
{
    sf::Color withAlpha(sf::Color color, std::uint8_t opacity)
    {
        color.a = static_cast<std::uint8_t>(static_cast<unsigned int>(color.a) * opacity / 255u);
        return color;
    }

    std::size_t utf8CharacterLength(unsigned char firstByte)
    {
        if ((firstByte & 0x80u) == 0u)
            return 1;
        if ((firstByte & 0xE0u) == 0xC0u)
            return 2;
        if ((firstByte & 0xF0u) == 0xE0u)
            return 3;
        if ((firstByte & 0xF8u) == 0xF0u)
            return 4;
        return 1;
    }
}

outBox::outBox(const sf::Font &font, sf::Vector2f viewSize, sf::Vector2f cardSize)
    : _shadow(cardSize, 20.f), _card(cardSize, 20.f), _leftAccent({5.f, std::max(24.f, cardSize.y - 36.f)}, 2.5f),
      _statusDot(5.f), _titleText(font, "", 22), _messageText(font, "", 20),
      _basePosition({(viewSize.x - cardSize.x) / 2.f, 64.f}), _cardSize(cardSize)
{
    _shadow.setFillColor({15, 23, 42, 22});

    _card.setFillColor(_baseCardColor);
    _card.setOutlineThickness(1.f);
    _card.setOutlineColor(_baseOutlineColor);

    _leftAccent.setFillColor(_baseAccentColor);
    _statusDot.setFillColor(_baseAccentColor);

    _titleText.setStyle(sf::Text::Bold);
    _titleText.setFillColor(_baseTitleColor);
    _messageText.setFillColor(_baseMessageColor);

    _closeLine1.setSize({18.f, 2.5f});
    _closeLine2.setSize({18.f, 2.5f});

    _closeLine1.setOrigin({9.f, 1.25f});
    _closeLine2.setOrigin({9.f, 1.25f});

    _closeLine1.setRotation(sf::degrees(45.f));
    _closeLine2.setRotation(sf::degrees(-45.f));

    _closeLine1.setFillColor(_baseHintColor);
    _closeLine2.setFillColor(_baseHintColor);

    updateLayout(0.f);
    applyAlpha(0);
}

std::string outBox::wrapUtf8(const std::string &text, std::size_t maxCharsPerLine)
{
    if (maxCharsPerLine == 0)
        return text;

    std::string wrapped;
    wrapped.reserve(text.size() + text.size() / maxCharsPerLine + 2);

    std::size_t lineLength = 0;
    std::size_t i = 0;

    while (i < text.size())
    {
        const unsigned char firstByte = static_cast<unsigned char>(text[i]);
        std::size_t charLength = utf8CharacterLength(firstByte);
        if (i + charLength > text.size())
            charLength = 1;

        if (text[i] == '\n')
        {
            wrapped.push_back('\n');
            lineLength = 0;
            ++i;
            continue;
        }

        if (text[i] == ' ' && lineLength >= maxCharsPerLine)
        {
            wrapped.push_back('\n');
            lineLength = 0;
            ++i;
            continue;
        }

        wrapped.append(text, i, charLength);
        ++lineLength;
        i += charLength;

        if (lineLength >= maxCharsPerLine && i < text.size() && text[i] != ' ' && text[i] != '\n')
        {
            wrapped.push_back('\n');
            lineLength = 0;
        }
    }

    return wrapped;
}

void outBox::updateLayout(float animationProgress)
{
    const float progress = std::clamp(animationProgress, 0.f, 2.f);
    const float verticalOffset = (1.f - progress) * 14.f;
    const sf::Vector2f position{_basePosition.x, _basePosition.y + verticalOffset};

    _shadow.setPosition({position.x, position.y + 7.f});
    _card.setPosition(position);
    _leftAccent.setPosition({position.x + 15.f, position.y + 18.f});
    _statusDot.setPosition({position.x + 30.f, position.y + 25.f});

    _titleText.setPosition({position.x + 48.f, position.y + 15.f});
    _messageText.setPosition({position.x + 30.f, position.y + 55.f});

    const sf::Vector2f closePosition{position.x + _cardSize.x - 29.f, position.y + 29.f};

    _closeLine1.setPosition(closePosition);
    _closeLine2.setPosition(closePosition);
}

void outBox::applyAlpha(std::uint8_t alpha)
{
    _alpha = alpha;

    _shadow.setFillColor(withAlpha({15, 23, 42, 22}, alpha));
    _card.setFillColor(withAlpha(_baseCardColor, alpha));
    _card.setOutlineColor(withAlpha(_baseOutlineColor, alpha));
    _leftAccent.setFillColor(withAlpha(_baseAccentColor, alpha));
    _statusDot.setFillColor(withAlpha(_baseAccentColor, alpha));
    _titleText.setFillColor(withAlpha(_baseTitleColor, alpha));
    _messageText.setFillColor(withAlpha(_baseMessageColor, alpha));
    _closeLine1.setFillColor(withAlpha(_baseHintColor, alpha));
    _closeLine2.setFillColor(withAlpha(_baseHintColor, alpha));
}

void outBox::show(const std::string &message, NotifyType type, float durationSec, float fadeSec)
{
    switch (type)
    {
    case NotifyType::Error:
        _baseAccentColor = {220, 70, 82, 255};
        _titleText.setString(localizedString(_language, "Error"));
        break;
    case NotifyType::Success:
        _baseAccentColor = {22, 163, 110, 255};
        _titleText.setString(localizedString(_language, "Success"));
        break;
    case NotifyType::Info:
        _baseAccentColor = {59, 130, 246, 255};
        _titleText.setString(localizedString(_language, "Notice"));
        break;
    }

    const std::string wrappedMessage = wrapUtf8(message, 46);
    _messageText.setString(sf::String::fromUtf8(wrappedMessage.begin(), wrappedMessage.end()));

    const auto palette = uiTheme::palette(_darkTheme);
    _baseCardColor = palette.card;
    _baseOutlineColor = palette.border;
    _baseTitleColor = palette.text;
    _baseMessageColor = palette.muted;
    _baseHintColor = palette.muted;

    _duration = std::max(0.f, durationSec);
    _fadeDuration = std::clamp(fadeSec, 0.f, _duration);
    _clock.restart();
    _dismissClock.restart();
    _visible = true;
    _dismissing = false;

    updateLayout(0.f);
    applyAlpha(0);
}

void outBox::hide()
{
    if (!_visible || _dismissing)
        return;

    _dismissing = true;
    _dismissStartAlpha = _alpha;
    _dismissClock.restart();
}

bool outBox::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (!_visible || _dismissing)
        return false;

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape)
        {
            hide();
            return true;
        }
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f worldPosition = window.mapPixelToCoords(mouse->position);
            if (_card.getGlobalBounds().contains(worldPosition))
            {
                hide();
                return true;
            }
        }
    }

    return false;
}

void outBox::update()
{
    if (!_visible)
        return;

    if (_dismissing)
    {
        const float progress = std::clamp(
            _dismissClock.getElapsedTime().asSeconds() / _dismissDuration,
            0.f,
            1.f);

        updateLayout(1.f + progress);
        applyAlpha(static_cast<std::uint8_t>((1.f - progress) * _dismissStartAlpha));

        if (progress >= 1.f)
        {
            _visible = false;
            _dismissing = false;
        }
        return;
    }

    const float elapsed = _clock.getElapsedTime().asSeconds();
    if (_duration > 0.f && elapsed >= _duration)
    {
        hide();
        return;
    }

    const float entranceProgress = std::clamp(elapsed / _entranceDuration, 0.f, 1.f);
    float opacity = entranceProgress;

    if (_duration > 0.f && _fadeDuration > 0.f && elapsed > _duration - _fadeDuration)
    {
        const float remaining = _duration - elapsed;
        opacity = std::min(opacity, std::clamp(remaining / _fadeDuration, 0.f, 1.f));
    }

    const auto palette = uiTheme::palette(_darkTheme);
    _baseCardColor = palette.card;
    _baseOutlineColor = palette.border;
    _baseTitleColor = palette.text;
    _baseMessageColor = palette.muted;
    _baseHintColor = palette.muted;

    updateLayout(entranceProgress);
    applyAlpha(static_cast<std::uint8_t>(opacity * 255.f));
}

void outBox::draw(sf::RenderWindow &window) const
{
    if (!_visible || _alpha == 0)
        return;

    window.draw(_shadow);
    window.draw(_card);
    window.draw(_leftAccent);
    window.draw(_statusDot);
    window.draw(_titleText);
    window.draw(_messageText);
    window.draw(_closeLine1);
    window.draw(_closeLine2);
}