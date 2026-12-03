#include "inputBox.hpp"

namespace
{
    sf::String toSfString(const std::string &utf8)
    {
        return sf::String::fromUtf8(utf8.begin(), utf8.end());
    }
}

inputBox::inputBox(sf::Vector2f boxSize, sf::Vector2f boxPositions, const sf::Font &font, sf::Color color)
    : box(boxSize, boxPositions, font), _caret(boxSize, boxPositions)
{
    this->_caret.setColor(color);
}

void inputBox::setColor()
{
    if (_darkTheme)
    {
        _text.setFillColor({235, 240, 248});
        setColorCaret({235, 240, 248});

        if (_isFocused)
        {
            _box.setFillColor({43, 56, 75});
            _box.setOutlineColor({59, 130, 246});
            _box.setOutlineThickness(3.f);
        }
        else
        {
            _box.setFillColor({34, 43, 58});
            _box.setOutlineColor({76, 89, 108});
            _box.setOutlineThickness(2.f);
        }
        return;
    }

    _text.setFillColor(sf::Color::Black);
    setColorCaret(sf::Color::Black);

    if (_isFocused)
    {
        _box.setFillColor({245, 248, 255});
        _box.setOutlineColor({30, 144, 255});
        _box.setOutlineThickness(3.f);
        return;
    }

    _box.setFillColor({255, 255, 255});
    _box.setOutlineColor({170, 180, 195});
    _box.setOutlineThickness(2.f);
}

void inputBox::setTheme(bool darkTheme)
{
    if (_darkTheme == darkTheme)
        return;

    _darkTheme = darkTheme;
    setColor();
}

void inputBox::setFocus(bool focus)
{
    this->_isFocused = focus;
    this->_caret.setVisible(focus);
}

void inputBox::setColorCaret(sf::Color color)
{
    this->_caret.setColor(color);
}

sf::FloatRect inputBox::getBoxBorder() const
{
    return this->_box.getGlobalBounds();
}

const std::string &inputBox::getText() const
{
    return this->_inputText;
}

void inputBox::setText(const std::string &text)
{
    this->_inputText = text;
    const sf::String current = toSfString(this->_inputText);
    this->updateTextScale(current);
    this->_text.setString(current);
    this->_caretPos = current.getSize();
    this->moveCaret();
}

void inputBox::draw(sf::RenderWindow &window) const
{
    window.draw(this->_box);
    window.draw(this->_text);

    if (this->_isFocused)
    {
        this->_caret.draw(window);
    }
}

void inputBox::updateTextScale(const sf::String &str)
{
    if (this->_baseCharacterSize == 0)
        this->_baseCharacterSize = this->_text.getCharacterSize();

    const float maxAllowedWidth = this->getBoxBorder().size.x - 16.f;
    unsigned int size = this->_baseCharacterSize;

    sf::Text probe = this->_text;
    probe.setCharacterSize(size);
    probe.setString(str);

    while (size > 12u && probe.getLocalBounds().size.x > maxAllowedWidth)
    {
        --size;
        probe.setCharacterSize(size);
    }

    this->_text.setCharacterSize(size);
}

float inputBox::caretXForIndex(std::size_t charIndex) const
{
    const sf::String current = toSfString(this->_inputText);
    const std::size_t clamped = std::min(charIndex, current.getSize());

    sf::Text prefixText = this->_text;
    prefixText.setString(current.substring(0, clamped));

    const float baseX = this->_text.getPosition().x;
    if (clamped == 0)
        return baseX;

    const auto bounds = prefixText.getLocalBounds();
    return baseX + bounds.position.x + bounds.size.x;
}

void inputBox::moveCaret()
{
    this->_caret.setPosition(caretXForIndex(this->_caretPos));
}

void inputBox::handleMouseClick(sf::Vector2f worldPos)
{
    if (!this->getBoxBorder().contains(worldPos))
        return;

    const sf::String current = toSfString(this->_inputText);
    std::size_t bestIndex = 0;
    float bestDist = std::abs(worldPos.x - caretXForIndex(0));

    for (std::size_t i = 1; i <= current.getSize(); ++i)
    {
        const float dist = std::abs(worldPos.x - caretXForIndex(i));
        if (dist < bestDist)
        {
            bestDist = dist;
            bestIndex = i;
        }
    }

    this->_caretPos = bestIndex;
    this->moveCaret();
    this->_caret.setVisible(true);
}

void inputBox::removeCharacterBeforeCaret()
{
    sf::String current = toSfString(this->_inputText);
    if (this->_caretPos == 0 || current.isEmpty())
        return;

    current.erase(this->_caretPos - 1, 1);
    --this->_caretPos;
    const auto utf8 = current.toUtf8();
    this->_inputText.assign(reinterpret_cast<const char *>(utf8.data()), utf8.size());
    this->_text.setString(current);
}

void inputBox::removeCharacterAtCaret()
{
    sf::String current = toSfString(this->_inputText);
    if (this->_caretPos >= current.getSize())
        return;

    current.erase(this->_caretPos, 1);
    const auto utf8 = current.toUtf8();
    this->_inputText.assign(reinterpret_cast<const char *>(utf8.data()), utf8.size());
    this->_text.setString(current);
}

void inputBox::handleKeyPressed(const sf::Keyboard::Key &key)
{
    const sf::String current = toSfString(this->_inputText);

    switch (key)
    {
    case sf::Keyboard::Key::Left:
        if (this->_caretPos > 0)
        {
            --this->_caretPos;
            this->moveCaret();
            this->_caret.setVisible(true);
        }
        break;

    case sf::Keyboard::Key::Right:
        if (this->_caretPos < current.getSize())
        {
            ++this->_caretPos;
            this->moveCaret();
            this->_caret.setVisible(true);
        }
        break;

    case sf::Keyboard::Key::Backspace:
        this->removeCharacterBeforeCaret();
        this->moveCaret();
        this->_caret.setVisible(true);
        break;

    case sf::Keyboard::Key::Delete:
        this->removeCharacterAtCaret();
        this->moveCaret();
        this->_caret.setVisible(true);
        break;

    default:
        break;
    }
}

void inputBox::inputCharacter(char32_t &codeCharacter)
{
    // Accept printable Unicode characters (including Cyrillic addresses),
    // while rejecting control characters and invalid Unicode scalar values.
    if (codeCharacter < 0x20 ||
        (codeCharacter >= 0x7F && codeCharacter <= 0x9F) ||
        (codeCharacter >= 0xD800 && codeCharacter <= 0xDFFF) ||
        codeCharacter > 0x10FFFF)
    {
        return;
    }

    sf::String current = toSfString(this->_inputText);
    if (this->_caretPos > current.getSize())
        this->_caretPos = current.getSize();

    sf::String futureStr = current;
    futureStr.insert(this->_caretPos, codeCharacter);

    sf::Text futureText = this->_text;
    futureText.setString(futureStr);

    const float maxAllowedWidth = this->getBoxBorder().size.x - 10.f;
    if (futureText.getLocalBounds().size.x < maxAllowedWidth)
    {
        current = futureStr;
        ++this->_caretPos;
        const auto utf8 = current.toUtf8();
        this->_inputText.assign(reinterpret_cast<const char *>(utf8.data()), utf8.size());
        this->_text.setString(current);
    }
}

void inputBox::handleTextEntered(const sf::Event::TextEntered &textEntered)
{
    char32_t codeCharacter = textEntered.unicode;
    this->inputCharacter(codeCharacter);

    this->moveCaret();
}

void inputBox::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left && this->getBoxBorder().contains(window.mapPixelToCoords(mouse->position)))
        {
            this->setFocus(true);
            handleMouseClick(window.mapPixelToCoords(mouse->position));
            return;
        }
    }
    handleEvent(event);
}

void inputBox::handleEvent(const sf::Event &event)
{
    if (!this->_isFocused)
    {
        return;
    }

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        this->handleKeyPressed(key->code);
    }
    else if (const auto *textEntered = event.getIf<sf::Event::TextEntered>())
    {
        this->handleTextEntered(*textEntered);
    }
}