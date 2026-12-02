#include "mapEntryScreen.hpp"

#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

mapEntryScreen::mapEntryScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _title(font, "Find a car", 58),
      _subtitle(font, "Choose how you want to discover available cars", 22),
      _mapCard({640.f, 330.f}, 24.f),
      _addressCard({640.f, 300.f}, 24.f),
      _mapBadge({194.f, 38.f}, 16.f),
      _addressBadge({150.f, 38.f}, 16.f),
      _mapHeading(font, "Interactive map", 30),
      _mapDescription(font, "Explore the area and see available cars\nright where they are parked.", 19),
      _mapStatus(font, "IN DEVELOPMENT", 15),
      _addressHeading(font, "Search by address", 30),
      _addressDescription(font, "Enter a pickup address and discover cars\navailable within a 500 m radius.", 19),
      _radiusValue(font, "500 m radius", 21),
      _comingSoon(font, "COMING SOON", 15),
      _miniMapBg({220.f, 220.f}, 18.f),
      _roadOne({218.f, 10.f}),
      _roadTwo({218.f, 10.f}),
      _roadThree({114.f, 7.f}),
      _mapPinOuter(24.f),
      _mapPinInner(9.f),
      _screenLanguage(refSwitch.language())
{
    _title.setPosition({80.f, 54.f});
    _subtitle.setPosition({84.f, 127.f});

    _mapCard.setPosition({80.f, 220.f});
    _mapBadge.setPosition({112.f, 455.f});
    _mapHeading.setPosition({112.f, 267.f});
    _mapDescription.setPosition({112.f, 322.f});
    _mapStatus.setPosition({130.f, 465.f});

    _miniMapBg.setPosition({470.f, 275.f});

    _roadOne.setOrigin({109.f, 5.f});
    _roadOne.setPosition({580.f, 395.f});
    _roadOne.setRotation(sf::degrees(0.f));

    _roadTwo.setOrigin({109.f, 5.f});
    _roadTwo.setPosition({610.f, 385.f});
    _roadTwo.setRotation(sf::degrees(90.f));

    _roadThree.setOrigin({0.f, 3.5f});
    _roadThree.setPosition({525.f, 276.f});
    _roadThree.setRotation(sf::degrees(90.f));

    _mapPinOuter.setOrigin({22.f, 22.f});
    _mapPinOuter.setPosition({610.f, 395.f});

    _mapPinInner.setOrigin({8.f, 8.f});
    _mapPinInner.setPosition({610.f, 395.f});

    _addressCard.setPosition({80.f, 590.f});
    _addressHeading.setPosition({112.f, 632.f});
    _addressDescription.setPosition({112.f, 688.f});
    _addressBadge.setPosition({112.f, 790.f});
    _radiusValue.setPosition({132.f, 798.f});
    _comingSoon.setPosition({520.f, 800.f});

    addButton(font, "Back to profile", 22, {80.f, 1010.f}, {640.f, 60.f}, STATEWIN::PROFILE);
    applyLanguage();
}

void mapEntryScreen::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Find a car"));
    _subtitle.setString(localizedString(language, "Choose how you want to discover available cars"));
    _mapHeading.setString(localizedString(language, "Interactive map"));
    _mapDescription.setString(localizedString(language, "Explore the area and see available cars\nright where they are parked."));
    _mapStatus.setString(localizedString(language, "IN DEVELOPMENT"));
    _addressHeading.setString(localizedString(language, "Search by address"));
    _addressDescription.setString(localizedString(language, "Enter a pickup address and discover cars\navailable within a 200 m radius."));
    _radiusValue.setString(localizedString(language, "200 m radius"));
    _comingSoon.setString(localizedString(language, "COMING SOON"));
    _screenLanguage = language;
}

void mapEntryScreen::draw(sf::RenderWindow &window) const
{

    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    auto drawText = [&](const sf::Text &source, sf::Color color)
    {
        auto text = source;
        text.setFillColor(color);
        window.draw(text);
    };
    auto drawCard = [&](const roundedRectangle &source)
    {
        auto card = source;
        card.setFillColor(colors.card);
        card.setOutlineThickness(1.5f);
        card.setOutlineColor(colors.border);
        window.draw(card);
    };

    drawCard(_mapCard);
    drawCard(_addressCard);
    drawText(_title, colors.text);
    drawText(_subtitle, colors.muted);

    drawText(_mapHeading, colors.text);
    drawText(_mapDescription, colors.muted);
    auto mapBadge = _mapBadge;
    mapBadge.setFillColor(colors.accentSoft);
    mapBadge.setOutlineThickness(0.f);
    window.draw(mapBadge);
    drawText(_mapStatus, colors.accent);

    auto miniMap = _miniMapBg;
    miniMap.setFillColor(_referenceSwitch.isDarkTheme() ? sf::Color{24, 33, 46, 255} : sf::Color{232, 239, 247, 255});
    miniMap.setOutlineThickness(1.f);
    miniMap.setOutlineColor(colors.border);
    window.draw(miniMap);

    const sf::Color roadColor = _referenceSwitch.isDarkTheme()
                                    ? sf::Color{85, 105, 132, 190}
                                    : sf::Color{191, 207, 224, 220};
    for (const sf::RectangleShape *road : {&_roadOne, &_roadTwo, &_roadThree})
    {
        auto line = *road;
        line.setFillColor(roadColor);
        window.draw(line);
    }
    auto pinOuter = _mapPinOuter;
    pinOuter.setFillColor(colors.accent);
    window.draw(pinOuter);
    auto pinInner = _mapPinInner;
    pinInner.setFillColor(sf::Color::White);
    window.draw(pinInner);

    drawText(_addressHeading, colors.text);
    drawText(_addressDescription, colors.muted);
    auto addressBadge = _addressBadge;
    addressBadge.setFillColor(colors.accentSoft);
    addressBadge.setOutlineThickness(0.f);
    window.draw(addressBadge);
    drawText(_radiusValue, colors.accent);
    drawText(_comingSoon, colors.muted);

    drawButtons(window);
}

void mapEntryScreen::update()
{
    syncLanguage();
    if (_screenLanguage != _referenceSwitch.language())
        applyLanguage();
}

void mapEntryScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    handleButtonsEvent(event, window);
}
