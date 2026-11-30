#pragma once
#include "stateWin.hpp"
#include "user/User.hpp"
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>
#include "outBox.hpp"
#include <memory>

class AuthService;
class signUp;
class signIn;
class profile;

class referenceSwitch
{
private:
    STATEWIN _state = STATEWIN::SIGNIN;
    AuthService &_authService;
    std::unique_ptr<User> _currentUser;

    std::unique_ptr<signUp> _signUp;
    std::unique_ptr<signIn> _signIn;
    std::unique_ptr<profile> _profile;

    outBox _notifyBox;

public:
    referenceSwitch(AuthService &, const sf::Font &, sf::Vector2f, sf::Vector2f);
    ~referenceSwitch();

    AuthService &auth() { return _authService; }
    void setCurrentUser(std::unique_ptr<User> user);
    const User *currentUser() const { return _currentUser.get(); }

    void notify(const std::string &, NotifyType = NotifyType::Error, float = 3.5f);

    void setStateWin(STATEWIN);
    void handleEvent(const sf::Event &, const sf::RenderWindow &);
    void update();
    void draw(sf::RenderWindow &) const;
};