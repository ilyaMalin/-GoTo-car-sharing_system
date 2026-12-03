#ifndef TEXTBOX_HPP
#define TEXTBOX_HPP

#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Font.hpp>

#define SIZECHARACTER 22.5f

class textBox
{
private:
    sf::Text _text;

public:
    textBox(const sf::Font &, sf::String, float, sf::Vector2f);
    void draw(sf::RenderWindow &) const;
    void setColor(sf::Color color) { _text.setFillColor(color); }
    void setString(const std::string &text);
    void setString(const sf::String &text);
};

#endif