#ifndef BOX_HPP
#define BOX_HPP

#include "roundedRectangle.hpp"
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

#define CHARSCALEINTOBOX 0.75f

class box
{
protected:
    roundedRectangle _box;
    sf::Text _text;

public:
    box(sf::Vector2f, sf::Vector2f, const sf::Font &);
    virtual void draw(sf::RenderWindow &) const = 0;
    virtual sf::FloatRect getBoxBorder() const;
    virtual ~box() = default;
};

#endif
