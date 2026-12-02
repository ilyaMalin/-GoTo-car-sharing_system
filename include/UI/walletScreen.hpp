#pragma once

#include "display.hpp"
#include "inputBox.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <array>
#include <string>

class walletScreen : public display
{
private:
    sf::Text _title;
    sf::Text _subtitle;

    roundedRectangle _balanceCard;
    roundedRectangle _topUpCard;
    roundedRectangle _accentBar;
    sf::CircleShape _decorCircleLarge;
    sf::CircleShape _decorCircleSmall;

    sf::Text _balanceCaption;
    sf::Text _balanceValue;
    sf::Text _balanceFootnote;
    sf::Text _cardBrand;
    sf::Text _topUpHeading;
    sf::Text _topUpDescription;
    sf::Text _amountLabel;
    sf::Text _demoNotice;

    std::array<roundedRectangle, 4> _amountChips;
    std::array<sf::Text, 4> _amountChipTexts;
    std::array<double, 4> _quickAmounts{10.0, 25.0, 50.0, 100.0};
    int _selectedAmount = -1;

    inputBox _amountInput;
    std::string _screenLanguage;

    void applyLanguage();
    void refreshBalance();
    void selectQuickAmount(std::size_t index);
    void topUp();

public:
    walletScreen(referenceSwitch &, const sf::Font &);

    void onEnter();
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
    void handleButtonAction(STATEWIN) override;
};
