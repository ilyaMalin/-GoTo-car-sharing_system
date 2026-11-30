#include "referenceSwitch.hpp"
#include "db/AuthService.hpp"
#include "profile.hpp"
#include "settings.hpp"
#include "signIn.hpp"
#include "signUp.hpp"
#include "Localization.hpp"

referenceSwitch::referenceSwitch(AuthService &authService, const sf::Font &font, sf::Vector2f boxSize, sf::Vector2f boxPosition)
    : _authService(authService), _notifyBox(font)
{
    _signIn = std::make_unique<signIn>(*this, boxSize, boxPosition, font);
    _signUp = std::make_unique<signUp>(*this, boxSize, boxPosition, font);
    _profile = std::make_unique<profile>(*this, font);
    _settings = std::make_unique<settings>(*this, font);
}

referenceSwitch::~referenceSwitch() = default;

void referenceSwitch::setCurrentUser(std::unique_ptr<User> user)
{
    _currentUser = std::move(user);
    if (_currentUser)
        _language = _currentUser->settings().language;
    if (_profile)
    {
        _profile->setUser(_currentUser.get());
    }
}

bool referenceSwitch::saveCurrentUser()
{
    if (!_currentUser || !_authService.saveUser(*_currentUser))
        return false;
    _language = _currentUser->settings().language;
    return true;
}

bool referenceSwitch::isDarkTheme() const
{
    return _currentUser && _currentUser->settings().darkTheme;
}

sf::Color referenceSwitch::backgroundColor() const
{
    return isDarkTheme() ? sf::Color{25, 32, 44} : sf::Color{239, 243, 248};
}

void referenceSwitch::setStateWin(STATEWIN stateWin)
{
    if ((stateWin == STATEWIN::PROFILE || stateWin == STATEWIN::SETTINGS) && !_currentUser)
    {
        _state = STATEWIN::SIGNIN;
        return;
    }

    _state = stateWin;

    if (_state == STATEWIN::SIGNIN)
    {
        _currentUser.reset();
        if (_profile)
        {
            _profile->setUser(nullptr);
        }
    }
    else if (_state == STATEWIN::PROFILE && _profile)
    {
        _profile->setUser(_currentUser.get());
    }
}

void referenceSwitch::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (_notifyBox.handleEvent(event, window))
    {
        return;
    }

    switch (_state)
    {
    case STATEWIN::SIGNIN:
        _signIn->handleEvent(event, window);
        break;
    case STATEWIN::SIGNUP:
        _signUp->handleEvent(event, window);
        break;
    case STATEWIN::PROFILE:
        _profile->handleEvent(event, window);
        break;
    case STATEWIN::SETTINGS:
        _settings->handleEvent(event, window);
        break;
    default:
        break;
    }
}

void referenceSwitch::notify(const std::string &msg, NotifyType type, float sec)
{
    if (_currentUser && !_currentUser->settings().notifications && type != NotifyType::Error)
    {
        return;
    }
    _notifyBox.setLanguage(language());
    _notifyBox.show(localizedText(language(), msg), type, sec);
}

void referenceSwitch::update()
{
    switch (_state)
    {
    case STATEWIN::SIGNIN:
        _signIn->update();
        break;
    case STATEWIN::SIGNUP:
        _signUp->update();
        break;
    case STATEWIN::PROFILE:
        _profile->update();
        break;
    case STATEWIN::SETTINGS:
        _settings->update();
        break;
    default:
        break;
    }

    _notifyBox.update();
}

void referenceSwitch::draw(sf::RenderWindow &window) const
{
    switch (_state)
    {
    case STATEWIN::SIGNIN:
        _signIn->draw(window);
        break;
    case STATEWIN::SIGNUP:
        _signUp->draw(window);
        break;
    case STATEWIN::PROFILE:
        _profile->draw(window);
        break;
    case STATEWIN::SETTINGS:
        _settings->draw(window);
        break;
    default:
        break;
    }

    _notifyBox.draw(window);
}
