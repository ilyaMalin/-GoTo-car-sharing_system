#include "referenceSwitch.hpp"
#include "db/AuthService.hpp"
#include "profile.hpp"
#include "settings.hpp"
#include "driverLicenseScreen.hpp"
#include "walletScreen.hpp"
#include "rentalHistoryScreen.hpp"
#include "mapEntryScreen.hpp"
#include "signIn.hpp"
#include "signUp.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"

referenceSwitch::referenceSwitch(AuthService &authService, const sf::Font &font, sf::Vector2f boxSize, sf::Vector2f boxPosition)
    : _authService(authService), _notifyBox(font)
{
    _signIn = std::make_unique<signIn>(*this, boxSize, boxPosition, font);
    _signUp = std::make_unique<signUp>(*this, boxSize, boxPosition, font);
    _profile = std::make_unique<profile>(*this, font);
    _settings = std::make_unique<settings>(*this, font);
    _driverLicenseScreen = std::make_unique<driverLicenseScreen>(*this, font);
    _walletScreen = std::make_unique<walletScreen>(*this, font);
    _rentalHistoryScreen = std::make_unique<rentalHistoryScreen>(*this, font);
    _mapEntryScreen = std::make_unique<mapEntryScreen>(*this, font);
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
    return uiTheme::palette(isDarkTheme()).background;
}

void referenceSwitch::setStateWin(STATEWIN stateWin)
{
    if ((stateWin == STATEWIN::PROFILE || stateWin == STATEWIN::SETTINGS || stateWin == STATEWIN::DRIVER_LICENSE ||
         stateWin == STATEWIN::WALLET || stateWin == STATEWIN::RENTAL_HISTORY || stateWin == STATEWIN::MAP) &&
        !_currentUser)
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
    else if (_state == STATEWIN::DRIVER_LICENSE && _driverLicenseScreen)
    {
        _driverLicenseScreen->onEnter();
    }
    else if (_state == STATEWIN::WALLET && _walletScreen)
    {
        _walletScreen->onEnter();
    }
    else if (_state == STATEWIN::RENTAL_HISTORY && _rentalHistoryScreen)
    {
        _rentalHistoryScreen->onEnter();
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
    case STATEWIN::DRIVER_LICENSE:
        _driverLicenseScreen->handleEvent(event, window);
        break;
    case STATEWIN::WALLET:
        _walletScreen->handleEvent(event, window);
        break;
    case STATEWIN::RENTAL_HISTORY:
        _rentalHistoryScreen->handleEvent(event, window);
        break;
    case STATEWIN::MAP:
        _mapEntryScreen->handleEvent(event, window);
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
    _notifyBox.setDarkTheme(isDarkTheme());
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
    case STATEWIN::DRIVER_LICENSE:
        _driverLicenseScreen->update();
        break;
    case STATEWIN::WALLET:
        _walletScreen->update();
        break;
    case STATEWIN::RENTAL_HISTORY:
        _rentalHistoryScreen->update();
        break;
    case STATEWIN::MAP:
        _mapEntryScreen->update();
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
    case STATEWIN::DRIVER_LICENSE:
        _driverLicenseScreen->draw(window);
        break;
    case STATEWIN::WALLET:
        _walletScreen->draw(window);
        break;
    case STATEWIN::RENTAL_HISTORY:
        _rentalHistoryScreen->draw(window);
        break;
    case STATEWIN::MAP:
        _mapEntryScreen->draw(window);
        break;
    default:
        break;
    }

    _notifyBox.draw(window);
}
