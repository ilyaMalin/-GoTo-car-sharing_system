#include "inputBox.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Window/Clipboard.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>

namespace
{
std::size_t utf8CodepointCount(const std::string &s)
{
    std::size_t count = 0;
    for (unsigned char c : s)
    {
        if ((c & 0xC0u) != 0x80u)
            ++count;
    }
    return count;
}

std::size_t utf8ByteOffset(const std::string &s, std::size_t cpIndex)
{
    std::size_t cp = 0;
    std::size_t i = 0;
    while (i < s.size() && cp < cpIndex)
    {
        ++i;
        while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0u) == 0x80u)
            ++i;
        ++cp;
    }
    return i;
}

std::string encodeCodepoint(char32_t cp)
{
    std::string out;
    if (cp <= 0x7Fu)
    {
        out.push_back(static_cast<char>(cp));
    }
    else if (cp <= 0x7FFu)
    {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
    else if (cp <= 0xFFFFu)
    {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
    else if (cp <= 0x10FFFFu)
    {
        out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
    return out;
}
} // namespace

inputBox::inputBox(sf::Vector2f size, sf::Vector2f position, const sf::Font &font, sf::Color /*color*/)
    : box(size, position, font),
      _caret({2.f, std::clamp(size.y * 0.48f, 18.f, 26.f)}, {position.x + 16.f, position.y + (size.y - std::clamp(size.y * 0.48f, 18.f, 26.f)) * 0.5f})
{
    _fontSize = static_cast<unsigned int>(std::clamp(size.y * 0.34f, 15.f, 20.f));
    _box.setSize(size);
    _box.setPosition(position);
    _text.setCharacterSize(_fontSize);
    _text.setString("");

    setColor();
    moveCaret();
}

sf::FloatRect inputBox::toggleBounds() const
{
    const sf::Vector2f pos = _box.getPosition();
    const sf::Vector2f sz = _box.getSize();
    return {{pos.x + sz.x - 84.f, pos.y + 8.f}, {74.f, sz.y - 16.f}};
}

sf::String inputBox::displayString() const
{
    const sf::String raw = uiTheme::utf8(_inputText);
    if (_masked && !_revealed)
    {
        sf::String dots;
        for (std::size_t i = 0; i < raw.getSize(); ++i)
            dots += static_cast<char32_t>(0x2022); // bullet •
        return dots;
    }
    return raw;
}

void inputBox::syncVisibleText()
{
    const sf::String full = displayString();
    const std::size_t totalLen = full.getSize();
    _caretPos = std::min(_caretPos, totalLen);
    if (_scrollOffset > _caretPos)
        _scrollOffset = _caretPos;

    const float rightReserve = (_masked && _showMaskToggle) ? 94.f : 18.f;
    const float maxWidth = std::max(40.f, _box.getSize().x - 18.f - rightReserve);

    sf::Text probe(_text.getFont(), "", _fontSize);
    auto widthOf = [&](std::size_t start, std::size_t end) -> float
    {
        if (end <= start)
            return 0.f;
        probe.setString(full.substring(start, end - start));
        return probe.getLocalBounds().size.x;
    };

    while (_scrollOffset < _caretPos && widthOf(_scrollOffset, _caretPos) > maxWidth)
        ++_scrollOffset;

    std::size_t visibleEnd = _scrollOffset;
    while (visibleEnd < totalLen && widthOf(_scrollOffset, visibleEnd + 1) <= maxWidth)
        ++visibleEnd;

    const sf::String visible = full.substring(_scrollOffset, visibleEnd - _scrollOffset);
    _text.setString(visible);

    const sf::Vector2f pos = _box.getPosition();
    const float textY = pos.y + (_box.getSize().y - static_cast<float>(_fontSize)) * 0.5f - 3.f;
    _text.setPosition({pos.x + 16.f, textY});
}

float inputBox::caretXForIndex(std::size_t codepointIndex) const
{
    const sf::String full = displayString();
    const std::size_t clamped = std::clamp(codepointIndex, _scrollOffset, full.getSize());
    sf::Text probe(_text.getFont(), full.substring(_scrollOffset, clamped - _scrollOffset), _fontSize);
    return _box.getPosition().x + 16.f + probe.findCharacterPos(clamped - _scrollOffset).x;
}

void inputBox::moveCaret()
{
    syncVisibleText();
    const float x = caretXForIndex(_caretPos);
    _caret.setPosition(x);
}

void inputBox::setColor()
{
    const auto colors = uiTheme::palette(_darkTheme);
    _box.setFillColor(colors.inputBg);
    _box.setOutlineThickness(_isFocused ? 2.f : 1.2f);
    _box.setOutlineColor(_isFocused ? colors.borderFocus : colors.border);
    _text.setFillColor(colors.text);
    _caret.setColor(colors.accent);
}

void inputBox::setTheme(bool dark)
{
    _darkTheme = dark;
    setColor();
}

void inputBox::setFocus(bool focus)
{
    _isFocused = focus;
    setColor();
}

void inputBox::setPlaceholder(const sf::String &placeholder)
{
    _placeholder = placeholder;
}

void inputBox::setMasked(bool masked, bool showToggle)
{
    _masked = masked;
    _showMaskToggle = showToggle;
    moveCaret();
}

void inputBox::setLanguage(const std::string &language)
{
    _language = language;
}

sf::FloatRect inputBox::getBoxBorder() const
{
    return _box.getGlobalBounds();
}

const std::string &inputBox::getText() const
{
    return _inputText;
}

void inputBox::setText(const std::string &text)
{
    _inputText = text;
    _caretPos = utf8CodepointCount(_inputText);
    _scrollOffset = 0;
    moveCaret();
}

void inputBox::insertCodepoint(char32_t codepoint)
{
    const std::string utf8Char = encodeCodepoint(codepoint);
    const std::size_t bytePos = utf8ByteOffset(_inputText, _caretPos);
    _inputText.insert(bytePos, utf8Char);
    ++_caretPos;
    moveCaret();
}

void inputBox::removeCharacterBeforeCaret()
{
    if (_caretPos == 0 || _inputText.empty())
        return;

    const std::size_t startByte = utf8ByteOffset(_inputText, _caretPos - 1);
    const std::size_t endByte = utf8ByteOffset(_inputText, _caretPos);
    _inputText.erase(startByte, endByte - startByte);
    --_caretPos;
    moveCaret();
}

void inputBox::removeCharacterAtCaret()
{
    const std::size_t total = utf8CodepointCount(_inputText);
    if (_caretPos >= total)
        return;

    const std::size_t startByte = utf8ByteOffset(_inputText, _caretPos);
    const std::size_t endByte = utf8ByteOffset(_inputText, _caretPos + 1);
    _inputText.erase(startByte, endByte - startByte);
    moveCaret();
}

void inputBox::handleKeyPressed(const sf::Event::KeyPressed &key)
{
    const std::size_t total = utf8CodepointCount(_inputText);
    const bool ctrl = key.control || key.system;

    if (ctrl && key.code == sf::Keyboard::Key::V)
    {
        const sf::String clip = sf::Clipboard::getString();
        for (std::size_t i = 0; i < clip.getSize(); ++i)
        {
            const char32_t ch = clip[i];
            if (ch >= 32 && ch != 127)
                insertCodepoint(ch);
        }
        return;
    }

    if (ctrl && key.code == sf::Keyboard::Key::C)
    {
        if (!_masked || _revealed)
            sf::Clipboard::setString(uiTheme::utf8(_inputText));
        return;
    }

    switch (key.code)
    {
    case sf::Keyboard::Key::Left:
        if (_caretPos > 0)
        {
            --_caretPos;
            moveCaret();
        }
        break;
    case sf::Keyboard::Key::Right:
        if (_caretPos < total)
        {
            ++_caretPos;
            moveCaret();
        }
        break;
    case sf::Keyboard::Key::Home:
        _caretPos = 0;
        moveCaret();
        break;
    case sf::Keyboard::Key::End:
        _caretPos = total;
        moveCaret();
        break;
    case sf::Keyboard::Key::Backspace:
        removeCharacterBeforeCaret();
        break;
    case sf::Keyboard::Key::Delete:
        removeCharacterAtCaret();
        break;
    default:
        break;
    }
}

void inputBox::handleTextEntered(const sf::Event::TextEntered &text)
{
    const char32_t cp = text.unicode;
    if (cp < 32 || cp == 127)
        return;
    insertCodepoint(cp);
}

void inputBox::handleMouseClick(sf::Vector2f pos)
{
    if (_masked && _showMaskToggle && toggleBounds().contains(pos))
    {
        _revealed = !_revealed;
        moveCaret();
        _isFocused = true;
        setColor();
        return;
    }

    _isFocused = getBoxBorder().contains(pos);
    setColor();

    if (!_isFocused)
        return;

    const sf::String full = displayString();
    const float localX = pos.x;
    std::size_t bestIdx = _scrollOffset;
    float bestDist = 1e9f;
    for (std::size_t i = _scrollOffset; i <= full.getSize(); ++i)
    {
        const float cx = caretXForIndex(i);
        const float d = std::abs(cx - localX);
        if (d < bestDist)
        {
            bestDist = d;
            bestIdx = i;
        }
        if (cx > localX + 20.f)
            break;
    }
    _caretPos = bestIdx;
    moveCaret();
}

void inputBox::handleEvent(const sf::Event &event)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
            handleMouseClick({static_cast<float>(mouse->position.x), static_cast<float>(mouse->position.y)});
        return;
    }

    if (!_isFocused)
        return;

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
        handleKeyPressed(*key);
    else if (const auto *text = event.getIf<sf::Event::TextEntered>())
        handleTextEntered(*text);
}

void inputBox::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
            handleMouseClick(window.mapPixelToCoords(mouse->position));
        return;
    }

    if (!_isFocused)
        return;

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
        handleKeyPressed(*key);
    else if (const auto *text = event.getIf<sf::Event::TextEntered>())
        handleTextEntered(*text);
}

void inputBox::draw(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_darkTheme);

    // Subtle focus halo
    if (_isFocused)
    {
        roundedRectangle halo({_box.getSize().x + 6.f, _box.getSize().y + 6.f}, 15.f);
        halo.setPosition({_box.getPosition().x - 3.f, _box.getPosition().y - 3.f});
        sf::Color glow = colors.accent;
        glow.a = _darkTheme ? 55 : 35;
        halo.setFillColor(glow);
        window.draw(halo);
    }

    roundedRectangle rounded(_box.getSize(), 12.f);
    rounded.setPosition(_box.getPosition());
    rounded.setFillColor(colors.inputBg);
    rounded.setOutlineThickness(_isFocused ? 1.8f : 1.1f);
    rounded.setOutlineColor(_isFocused ? colors.borderFocus : colors.border);
    window.draw(rounded);

    if (_inputText.empty() && !_placeholder.isEmpty())
    {
        sf::Text ph(_text.getFont(), _placeholder, _fontSize);
        ph.setFillColor(colors.subtle);
        const float y = _box.getPosition().y + (_box.getSize().y - static_cast<float>(_fontSize)) * 0.5f - 3.f;
        ph.setPosition({_box.getPosition().x + 16.f, y});
        window.draw(ph);
    }
    else
    {
        window.draw(_text);
    }

    if (_isFocused)
        _caret.draw(window);

    if (_masked && _showMaskToggle)
    {
        const sf::FloatRect tb = toggleBounds();
        const bool hovered = uiTheme::isHovered(window, tb);
        roundedRectangle btn(tb.size, 8.f);
        btn.setPosition(tb.position);
        btn.setFillColor(hovered ? colors.accentSoft : colors.cardRaised);
        window.draw(btn);

        sf::Text toggleLabel(_text.getFont(),
                             localizedString(_language, _revealed ? "Hide" : "Show"),
                             13);
        toggleLabel.setFillColor(hovered ? colors.accent : colors.muted);
        uiTheme::centerTextInRect(toggleLabel, tb);
        window.draw(toggleLabel);
    }
}
