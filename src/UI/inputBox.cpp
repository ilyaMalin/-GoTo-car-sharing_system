#include "inputBox.hpp"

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
    _inputText = text;
    _text.setString(_inputText);
    moveCaret();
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

void inputBox::moveCaret()
{
    const float positionLastCharacter = this->_text.getPosition().x + this->_text.getLocalBounds().size.x;
    this->_caret.setPosition(positionLastCharacter);
}

void inputBox::removeLastCharacter()
{
    if (!this->_inputText.empty())
    {
        this->_inputText.pop_back();
        this->_text.setString(this->_inputText);
    }
}

void inputBox::handleKeyPressed(const sf::Keyboard::Key &key)
{
    switch (key)
    {
    case sf::Keyboard::Key::Backspace:
    {
        this->removeLastCharacter();
        this->moveCaret();
        break;
    }
    }
}

void inputBox::inputCharacter(char32_t &codeCharacter)
{
    if (codeCharacter <= FIRSTINVALIDCHAR || codeCharacter >= LASTINVALIDCHAR)
    {
        return;
    }

    sf::String futureTextString = this->_inputText + static_cast<char>(codeCharacter);

    sf::Text futureText = this->_text;
    futureText.setString(futureTextString);

    const auto boxBorder = this->getBoxBorder();
    float maxAllowedWidth = boxBorder.size.x - 10.f;

    float futureTextWidth = futureText.getLocalBounds().size.x;
    if (futureTextWidth < maxAllowedWidth)
    {
        this->_inputText += static_cast<char>(codeCharacter);
        this->_text.setString(this->_inputText);
    }
}

void inputBox::handleTextEntered(const sf::Event::TextEntered &textEntered)
{
    char32_t codeCharacter = textEntered.unicode;
    this->inputCharacter(codeCharacter);

    this->moveCaret();
}

void inputBox::handleEvent(const sf::Event &event)
{
    if (!this->_isFocused)
    {
        return;
    }

    if (event.is<sf::Event::KeyPressed>())
    {
        const auto code = event.getIf<sf::Event::KeyPressed>()->code;
        this->handleKeyPressed(code);
    }
    else if (event.is<sf::Event::TextEntered>())
    {
        const auto &textEntered = event.getIf<sf::Event::TextEntered>();
        this->handleTextEntered(*textEntered);
    }
}