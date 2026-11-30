#ifndef MAPSCREEN_HPP
#define MAPSCREEN_HPP

#include "display.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <vector>

class mapScreen : public display
{
private:
    sf::RectangleShape _screenBackground;
    sf::RectangleShape _mapArea;
    sf::RectangleShape _selectionCard;
    sf::Text _title;
    sf::Text _subtitle;
    sf::Text _selectedCarName;
    sf::Text _selectedCarPrice;

    std::vector<sf::RectangleShape> _roads;
    std::vector<sf::RectangleShape> _buildings;
    std::vector<sf::CircleShape> _carMarkers;
    std::vector<sf::Text> _markerLabels;
    std::vector<std::string> _carNames;
    std::vector<std::string> _carPrices;
    int _selectedCar = -1;

    void selectCar(std::size_t index);

public:
    mapScreen(referenceSwitch &, const sf::Font &);

    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};

#endif
