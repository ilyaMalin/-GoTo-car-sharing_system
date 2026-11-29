#include "box.hpp"

box::box(sf::Vector2f boxSize, sf::Vector2f boxPosition, const sf::Font &font)
    : _box(boxSize, 12.f), _text(font, "")
{
    _box.setPosition(boxPosition);
    _box.setFillColor({235, 238, 242});
    _box.setOutlineThickness(1.5f);
    _box.setOutlineColor({205, 212, 222});

    _text.setFillColor(sf::Color::Black);
    _text.setCharacterSize(static_cast<unsigned int>(boxSize.y * CHARSCALEINTOBOX));
    _text.setPosition({boxPosition.x + 12.f, boxPosition.y});
}

sf::FloatRect box::getBoxBorder() const
{
    return _box.getGlobalBounds();
}
