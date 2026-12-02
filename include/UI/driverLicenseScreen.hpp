#pragma once

#include "display.hpp"
#include "inputBox.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/Text.hpp>
#include <array>
#include <string>

class driverLicenseScreen : public display
{
private:
    sf::Text _title;
    sf::Text _subtitle;
    roundedRectangle _card;
    roundedRectangle _statusPill;
    roundedRectangle _removeButton;
    sf::Text _cardHeading;
    sf::Text _statusText;
    sf::Text _numberLabel;
    sf::Text _categoriesLabel;
    sf::Text _expiryLabel;
    sf::Text _numberHint;
    sf::Text _categoriesHint;
    sf::Text _expiryHint;
    sf::Text _removeButtonText;

    inputBox _numberInput;
    inputBox _categoriesInput;
    inputBox _expiryInput;

    std::string _screenLanguage;

    void applyLanguage();
    void loadFromUser();
    void updateStatus();
    void saveLicense();
    void removeLicense();

public:
    driverLicenseScreen(referenceSwitch &, const sf::Font &);

    void onEnter();
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
    void handleButtonAction(STATEWIN) override;
};
