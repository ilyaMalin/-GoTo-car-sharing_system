#pragma once

#include "display.hpp"
#include "inputBox.hpp"
#include <SFML/Graphics/Text.hpp>
#include <string>

class driverLicenseScreen : public display
{
private:
    const sf::Font &_font;
    inputBox _numberInput;
    inputBox _categoriesInput;
    inputBox _expiryInput;

    std::string _statusKey = "Not added";
    bool _hasDocument = false;
    bool _isValid = false;

    void loadFromUser();
    void updateStatus();
    void saveLicense();
    void removeLicense();

public:
    driverLicenseScreen(referenceSwitch &refSwitch, const sf::Font &font);

    void onEnter();
    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
    void handleButtonAction(STATEWIN target) override;
};
