#pragma once

#include "display.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <string>

class mapEntryScreen : public display
{
private:
    sf::Text _title;
    sf::Text _subtitle;
    roundedRectangle _mapCard;
    roundedRectangle _addressCard;
    roundedRectangle _mapBadge;
    roundedRectangle _addressBadge;
    sf::Text _mapHeading;
    sf::Text _mapDescription;
    sf::Text _mapStatus;
    sf::Text _addressHeading;
    sf::Text _addressDescription;
    sf::Text _radiusValue;
    sf::Text _comingSoon;
    sf::RectangleShape _roadOne;
    sf::RectangleShape _roadTwo;
    sf::RectangleShape _roadThree;
    roundedRectangle _miniMapBg;
    sf::CircleShape _mapPinOuter;
    sf::CircleShape _mapPinInner;
    std::string _screenLanguage;

    void applyLanguage();

public:
    mapEntryScreen(referenceSwitch &, const sf::Font &);

    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};
