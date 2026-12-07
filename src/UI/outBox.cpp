#include "outBox.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
sf::Color withAlpha(sf::Color c, std::uint8_t a)
{
    c.a = static_cast<std::uint8_t>((static_cast<unsigned int>(c.a) * a) / 255u);
    return c;
}
} // namespace

outBox::outBox(const sf::Font &font, sf::Vector2f viewSize, sf::Vector2f cardSize)
    : _shadow(cardSize, 16.f),
      _card(cardSize, 16.f),
      _leftAccent({5.f, cardSize.y - 24.f}, 2.5f),
      _statusDot(5.f),
      _titleText(font, "", 15),
      _messageText(font, "", 13),
      _closeLine1({14.f, 2.f}),
      _closeLine2({14.f, 2.f}),
      _cardSize(cardSize)
{
    _basePosition = {viewSize.x - cardSize.x - 24.f, 24.f};

    _closeLine1.setOrigin({7.f, 1.f});
    _closeLine2.setOrigin({7.f, 1.f});
    _closeLine1.setRotation(sf::degrees(45.f));
    _closeLine2.setRotation(sf::degrees(-45.f));
}

std::string outBox::wrapUtf8(const std::string &text, std::size_t maxCharsPerLine)
{
    if (text.empty() || maxCharsPerLine == 0)
        return text;

    std::vector<std::string> words;
    std::string current;
    for (char ch : text)
    {
        if (ch == ' ' || ch == '\n')
        {
            if (!current.empty())
            {
                words.push_back(current);
                current.clear();
            }
            if (ch == '\n')
                words.push_back("\n");
        }
        else
        {
            current.push_back(ch);
        }
    }
    if (!current.empty())
        words.push_back(current);

    auto utf8Len = [](const std::string &s) -> std::size_t
    {
        std::size_t count = 0;
        for (unsigned char c : s)
            if ((c & 0xC0u) != 0x80u)
                ++count;
        return count;
    };

    std::string out;
    std::size_t lineLen = 0;
    std::size_t lines = 1;
    for (const auto &word : words)
    {
        if (word == "\n")
        {
            if (lines >= 2)
                break;
            out.push_back('\n');
            lineLen = 0;
            ++lines;
            continue;
        }
        const std::size_t wlen = utf8Len(word);
        if (lineLen > 0 && lineLen + 1 + wlen > maxCharsPerLine)
        {
            if (lines >= 2)
            {
                out += "...";
                break;
            }
            out.push_back('\n');
            out += word;
            lineLen = wlen;
            ++lines;
        }
        else
        {
            if (lineLen > 0)
            {
                out.push_back(' ');
                ++lineLen;
            }
            out += word;
            lineLen += wlen;
        }
    }
    return out;
}

void outBox::show(const std::string &message, NotifyType type, float durationSec, float fadeSec)
{
    const auto colors = uiTheme::palette(_darkTheme);
    _baseCardColor = colors.card;
    _baseOutlineColor = colors.border;
    _baseTitleColor = colors.text;
    _baseMessageColor = colors.muted;

    std::string titleKey = "Information";
    switch (type)
    {
    case NotifyType::Error:
        _baseAccentColor = colors.danger;
        titleKey = "Error";
        break;
    case NotifyType::Success:
        _baseAccentColor = colors.success;
        titleKey = "Success";
        break;
    case NotifyType::Info:
        _baseAccentColor = colors.accent;
        titleKey = "Information";
        break;
    }

    _titleText.setString(localizedString(_language, titleKey));
    const std::string wrapped = wrapUtf8(message, 46);
    _messageText.setString(uiTheme::utf8(wrapped));

    const float textHeight = _messageText.getLocalBounds().size.y;
    const float targetHeight = std::max(84.f, 52.f + textHeight + 16.f);
    _cardSize.y = targetHeight;
    _card.setSize(_cardSize);
    _shadow.setSize(_cardSize);
    _leftAccent.setSize({5.f, _cardSize.y - 24.f});

    _duration = std::max(0.5f, durationSec);
    _fadeDuration = std::max(0.1f, fadeSec);
    _visible = true;
    _dismissing = false;
    _alpha = 0;
    _clock.restart();

    updateLayout(-14.f);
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

void outBox::updateLayout(float offsetY)
{
    const sf::Vector2f pos{_basePosition.x, _basePosition.y + offsetY};
    _shadow.setPosition({pos.x, pos.y + 4.f});
    _card.setPosition(pos);
    _card.setOutlineThickness(1.f);
    _leftAccent.setPosition({pos.x + 10.f, pos.y + 12.f});
    _statusDot.setPosition({pos.x + 26.f, pos.y + 20.f});
    _titleText.setPosition({pos.x + 42.f, pos.y + 15.f});
    _messageText.setPosition({pos.x + 26.f, pos.y + 42.f});

    const sf::Vector2f closeCenter{pos.x + _cardSize.x - 22.f, pos.y + 22.f};
    _closeLine1.setPosition(closeCenter);
    _closeLine2.setPosition(closeCenter);
}

void outBox::applyAlpha(std::uint8_t alpha)
{
    _alpha = alpha;
    _shadow.setFillColor(withAlpha(sf::Color{15, 23, 42, _darkTheme ? static_cast<std::uint8_t>(90) : static_cast<std::uint8_t>(28)}, alpha));
    _card.setFillColor(withAlpha(_baseCardColor, alpha));
    _card.setOutlineColor(withAlpha(_baseOutlineColor, alpha));
    _leftAccent.setFillColor(withAlpha(_baseAccentColor, alpha));
    _statusDot.setFillColor(withAlpha(_baseAccentColor, alpha));
    _titleText.setFillColor(withAlpha(_baseTitleColor, alpha));
    _messageText.setFillColor(withAlpha(_baseMessageColor, alpha));
    _closeLine1.setFillColor(withAlpha(_baseMessageColor, alpha));
    _closeLine2.setFillColor(withAlpha(_baseMessageColor, alpha));
}

bool outBox::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (!_visible)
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
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            const sf::FloatRect closeBounds({
                _card.getPosition().x + _cardSize.x - 40.f,
                _card.getPosition().y + 4.f
            }, {36.f, 36.f});
            if (closeBounds.contains(pos) || _card.getGlobalBounds().contains(pos))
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
        const float t = std::min(1.f, _dismissClock.getElapsedTime().asSeconds() / _dismissDuration);
        const std::uint8_t alpha = static_cast<std::uint8_t>(static_cast<float>(_dismissStartAlpha) * (1.f - t));
        updateLayout(-10.f * t);
        applyAlpha(alpha);
        if (t >= 1.f)
            _visible = false;
        return;
    }

    const float elapsed = _clock.getElapsedTime().asSeconds();
    if (elapsed < _entranceDuration)
    {
        const float t = elapsed / _entranceDuration;
        const float ease = 1.f - std::pow(1.f - t, 3.f);
        updateLayout(-14.f * (1.f - ease));
        applyAlpha(static_cast<std::uint8_t>(255.f * ease));
    }
    else if (elapsed < _duration)
    {
        updateLayout(0.f);
        applyAlpha(255);
    }
    else if (elapsed < _duration + _fadeDuration)
    {
        const float t = (elapsed - _duration) / _fadeDuration;
        updateLayout(-8.f * t);
        applyAlpha(static_cast<std::uint8_t>(255.f * (1.f - t)));
    }
    else
    {
        _visible = false;
    }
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
