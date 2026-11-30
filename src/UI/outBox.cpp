#include "outBox.hpp"

outBox::outBox(sf::Vector2f size, sf::Vector2f position, const sf::Font &font)
    : box(size, position, font)
{
}

void outBox::setVisible(bool visible)
{
    _isVisible = visible;
}

void outBox::setOutText(const std::string &outText)
{
    _text.setString(outText);
}

void outBox::draw(sf::RenderWindow &window) const
{
    if (_isVisible)
    {
        window.draw(_box);
        window.draw(_text);
    }
}
