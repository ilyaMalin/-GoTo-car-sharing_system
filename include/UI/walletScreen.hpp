#pragma once

#include "display.hpp"
#include "inputBox.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/Text.hpp>
#include <array>
#include <string>

class walletScreen : public display
{
private:
    const sf::Font &_font;
    std::array<double, 4> _quickAmounts{10.0, 25.0, 50.0, 100.0};
    int _selectedAmount = -1;
    std::string _balanceText = "0.00 BYN";

    inputBox _amountInput;

    void refreshBalance();
    void selectQuickAmount(std::size_t index);
    void topUp();

public:
    walletScreen(referenceSwitch &refSwitch, const sf::Font &font);

    void onEnter();
    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
    void handleButtonAction(STATEWIN target) override;
};
