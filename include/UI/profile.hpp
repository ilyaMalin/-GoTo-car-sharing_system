#ifndef PROFILE_HPP
#define PROFILE_HPP

#include "display.hpp"
#include "roundedRectangle.hpp"
#include "user/User.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <vector>

class profile : public display
{
private:
    sf::Text _title;
    sf::Text _findRideHeading;
    sf::Text _findRideDescription;

    roundedRectangle _findRideCard;
    roundedRectangle _findRideAccent;
    sf::RectangleShape _mapLineOne;
    sf::RectangleShape _mapLineTwo;
    sf::RectangleShape _mapLineThree;
    sf::CircleShape _mapPin;
    sf::CircleShape _mapPinCenter;

    std::vector<roundedRectangle> _sections;
    std::vector<sf::Text> _sectionTitles;
    std::vector<sf::Text> _sectionContents;

    void addSection(const sf::Font &, const std::string &, const std::string &,
                    sf::Vector2f, sf::Vector2f);

public:
    profile(referenceSwitch &, const sf::Font &);

    void setUser(const User *);
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};

#endif
