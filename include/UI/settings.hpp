#ifndef SETTINGS_HPP
#define SETTINGS_HPP

#include "display.hpp"
#include "roundedRectangle.hpp"
#include "inputBox.hpp"
#include <memory>
#include <string>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

class settings : public display
{
private:
    sf::Text _title;
    sf::Text _subtitle;

    roundedRectangle _preferencesCard;
    roundedRectangle _accountCard;
    roundedRectangle _languageControl;
    roundedRectangle _notificationsTrack;
    roundedRectangle _themeTrack;

    sf::CircleShape _notificationsKnob;
    sf::CircleShape _themeKnob;

    sf::RectangleShape _dividerOne;
    sf::RectangleShape _dividerTwo;

    sf::Text _preferencesHeading;
    sf::Text _languageLabel;
    sf::Text _languageDescription;
    sf::Text _languageValue;
    sf::Text _notificationsLabel;
    sf::Text _notificationsDescription;
    sf::Text _themeLabel;
    sf::Text _themeDescription;
    sf::Text _accountHeading;
    sf::Text _accountInfo;

    sf::Text _phoneLabel;
    sf::Text _emailLabel;
    std::unique_ptr<inputBox> _phoneInput;
    std::unique_ptr<inputBox> _emailInput;
    int _loadedUserId = -1;
    std::string _settingsLanguage;

    void refreshFromUser();
    void loadContactFields();
    void applyLanguage();
    bool persistSettings();
    void saveContactDetails();

public:
    settings(referenceSwitch &, const sf::Font &);

    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
    void handleButtonAction(STATEWIN) override;
};

#endif
