#ifndef PROFILE_HPP
#define PROFILE_HPP

#include "display.hpp"
#include "user/User.hpp"
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <vector>

class profile : public display
{
private:
    const sf::Font &_font;
    std::string _displayName;
    std::string _phoneText;
    std::string _emailText;
    std::string _balanceText;
    std::string _licenseLine1;
    std::string _licenseLine2;
    std::string _licenseStatusKey = "Not added";
    bool _licenseValid = false;
    bool _licenseAdded = false;
    std::string _historyLine1;
    std::string _historyLine2;
    std::string _settingsLine1;
    std::string _settingsLine2;

public:
    profile(referenceSwitch &refSwitch, const sf::Font &font);

    void setUser(const User *user);
    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
};

#endif
