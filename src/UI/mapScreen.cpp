#include "mapScreen.hpp"
#include "referenceSwitch.hpp"
#include <SFML/Window/Mouse.hpp>

mapScreen::mapScreen(referenceSwitch &referenceSwitch, const sf::Font &font)
    : display(referenceSwitch),
      _screenBackground({800.f, 1200.f}),
      _mapArea({720.f, 760.f}),
      _selectionCard({720.f, 150.f}),
      _title(font, "Find a car", 48),
      _subtitle(font, "Choose an available car nearby", 22),
      _selectedCarName(font, "Select a car on the map", 25),
      _selectedCarPrice(font, "Tap a marker to see availability and price.", 19),
      _carNames{"Toyota Yaris · Hybrid", "Volkswagen Polo · Compact", "Skoda Octavia · Comfort", "Kia Ceed · Comfort"},
      _carPrices{"From 8.50 BYN / hour", "From 7.00 BYN / hour", "From 9.50 BYN / hour", "From 8.00 BYN / hour"}
{
    _screenBackground.setFillColor({239, 243, 248});
    _mapArea.setPosition({40.f, 150.f});
    _mapArea.setFillColor({225, 237, 220});
    _mapArea.setOutlineThickness(1.f);
    _mapArea.setOutlineColor({205, 215, 205});

    _title.setPosition({48.f, 35.f});
    _title.setFillColor({35, 45, 60});
    _subtitle.setPosition({52.f, 95.f});
    _subtitle.setFillColor({90, 100, 115});

    const auto addRoad = [this](sf::Vector2f position, sf::Vector2f size)
    {
        sf::RectangleShape road(size);
        road.setPosition(position);
        road.setFillColor({205, 211, 216});
        _roads.push_back(road);
    };
    addRoad({40.f, 275.f}, {720.f, 34.f});
    addRoad({40.f, 490.f}, {720.f, 38.f});
    addRoad({40.f, 705.f}, {720.f, 34.f});
    addRoad({165.f, 150.f}, {34.f, 760.f});
    addRoad({390.f, 150.f}, {38.f, 760.f});
    addRoad({610.f, 150.f}, {34.f, 760.f});

    const auto addBuilding = [this](sf::Vector2f position, sf::Vector2f size)
    {
        sf::RectangleShape building(size);
        building.setPosition(position);
        building.setFillColor({247, 232, 210});
        building.setOutlineThickness(1.f);
        building.setOutlineColor({231, 218, 198});
        _buildings.push_back(building);
    };
    addBuilding({72.f, 180.f}, {72.f, 72.f});
    addBuilding({220.f, 180.f}, {145.f, 72.f});
    addBuilding({448.f, 180.f}, {128.f, 72.f});
    addBuilding({645.f, 180.f}, {88.f, 72.f});
    addBuilding({72.f, 330.f}, {72.f, 130.f});
    addBuilding({220.f, 330.f}, {145.f, 130.f});
    addBuilding({448.f, 330.f}, {128.f, 130.f});
    addBuilding({645.f, 330.f}, {88.f, 130.f});
    addBuilding({72.f, 555.f}, {72.f, 130.f});
    addBuilding({220.f, 555.f}, {145.f, 130.f});
    addBuilding({448.f, 555.f}, {128.f, 130.f});
    addBuilding({645.f, 555.f}, {88.f, 130.f});
    addBuilding({72.f, 755.f}, {72.f, 122.f});
    addBuilding({220.f, 755.f}, {145.f, 122.f});
    addBuilding({448.f, 755.f}, {128.f, 122.f});
    addBuilding({645.f, 755.f}, {88.f, 122.f});

    const std::vector<sf::Vector2f> carPositions{
        {275.f, 292.f}, {525.f, 510.f}, {335.f, 720.f}, {665.f, 292.f}};
    for (std::size_t i = 0; i < carPositions.size(); ++i)
    {
        sf::CircleShape marker(23.f);
        marker.setPosition({carPositions[i].x - 23.f, carPositions[i].y - 23.f});
        marker.setFillColor({35, 130, 205});
        marker.setOutlineThickness(3.f);
        marker.setOutlineColor(sf::Color::White);
        _carMarkers.push_back(marker);

        sf::Text label(font, std::to_string(i + 1), 18);
        const auto bounds = label.getLocalBounds();
        label.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                         bounds.position.y + bounds.size.y / 2.f});
        label.setPosition(carPositions[i]);
        label.setFillColor(sf::Color::White);
        _markerLabels.push_back(label);
    }

    _selectionCard.setPosition({40.f, 930.f});
    _selectionCard.setFillColor(sf::Color::White);
    _selectionCard.setOutlineThickness(1.f);
    _selectionCard.setOutlineColor({218, 225, 234});
    _selectedCarName.setPosition({64.f, 952.f});
    _selectedCarName.setFillColor({35, 45, 60});
    _selectedCarPrice.setPosition({64.f, 1002.f});
    _selectedCarPrice.setFillColor({90, 100, 115});

    addButton(font, "My profile", 20, {40.f, 1095.f}, {720.f, 58.f}, STATEWIN::PROFILE);
}

void mapScreen::selectCar(std::size_t index)
{
    if (index >= _carMarkers.size())
        return;

    _selectedCar = static_cast<int>(index);
    _selectedCarName.setString(_carNames[index]);
    _selectedCarPrice.setString(_carPrices[index]);

    for (std::size_t i = 0; i < _carMarkers.size(); ++i)
    {
        _carMarkers[i].setFillColor(i == index ? sf::Color(20, 110, 210) : sf::Color(35, 130, 205));
    }
}

void mapScreen::draw(sf::RenderWindow &window) const
{
    window.draw(_screenBackground);
    window.draw(_title);
    window.draw(_subtitle);
    window.draw(_mapArea);

    for (const auto &building : _buildings)
        window.draw(building);
    for (const auto &road : _roads)
        window.draw(road);
    for (std::size_t i = 0; i < _carMarkers.size(); ++i)
    {
        window.draw(_carMarkers[i]);
        window.draw(_markerLabels[i]);
    }

    window.draw(_selectionCard);
    window.draw(_selectedCarName);
    window.draw(_selectedCarPrice);
    drawButtons(window);
}

void mapScreen::update()
{
}

void mapScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleButtonsEvent(event, window))
        return;

    const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>();
    if (!mouse || mouse->button != sf::Mouse::Button::Left)
        return;

    const auto mousePosition = window.mapPixelToCoords(mouse->position);
    for (std::size_t i = 0; i < _carMarkers.size(); ++i)
    {
        if (_carMarkers[i].getGlobalBounds().contains(mousePosition))
        {
            selectCar(i);
            return;
        }
    }
}
