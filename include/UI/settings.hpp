#ifndef SETTINGS_HPP
#define SETTINGS_HPP

#include "display.hpp"
#include "inputBox.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <memory>
#include <string>

class settings : public display
{
private:
    const sf::Font &_font;
    std::unique_ptr<inputBox> _phoneInput;
    std::unique_ptr<inputBox> _emailInput;

    int _loadedUserId = -1;
    std::string _settingsLanguage;
    bool _notificationsOn = true;
    bool _darkThemeOn = false;
    std::string _accountLogin;
    int _accountId = 0;

    void refreshFromUser();
    void loadContactFields();
    bool persistSettings();
    void saveContactDetails();

public:
    settings(referenceSwitch &refSwitch, const sf::Font &font);

    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
    void handleButtonAction(STATEWIN target) override;
};

#endif
