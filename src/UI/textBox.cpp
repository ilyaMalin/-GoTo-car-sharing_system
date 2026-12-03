#include "textBox.hpp"

textBox::textBox(const sf::Font &font, sf::String text, float sizeChar, sf::Vector2f textPosition)
    : _text(font, text, sizeChar)
{
    this->_text.setPosition(textPosition);
    this->_text.setFillColor(sf::Color::Black);
}

void textBox::draw(sf::RenderWindow &window) const
{
    window.draw(this->_text);
}

void textBox::setString(const std::string &text)
{
    _text.setString(
        sf::String::fromUtf8(text.begin(), text.end()));
}

void textBox::setString(const sf::String &text)
{
    _text.setString(text);
}