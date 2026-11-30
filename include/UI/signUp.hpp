#ifndef SIGNUP_HPP
#define SIGNUP_HPP

#include "formScreen.hpp"

class signUp : public formScreen
{
public:
    signUp(referenceSwitch &, sf::Vector2f, sf::Vector2f, const sf::Font &);
    void handleButtonAction(STATEWIN) override;
};

#endif
