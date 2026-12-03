#include "referenceSwitch.hpp"
#include "db/AuthService.hpp"
#include "profile.hpp"
#include "settings.hpp"
#include "driverLicenseScreen.hpp"
#include "walletScreen.hpp"
#include "rentalHistoryScreen.hpp"
#include "mapEntryScreen.hpp"
#include "addressSearchScreen.hpp"
#include "interactiveMapScreen.hpp"
#include "db/TableRental.hpp"
#include "db/TableUser.hpp"
#include "VehicleSearchData.hpp"
#include "signIn.hpp"
#include "signUp.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <exception>
#include <utility>

referenceSwitch::referenceSwitch(AuthService &authService, TableUser &users, TableRental &rentals, const sf::Font &font, sf::Vector2f boxSize, sf::Vector2f boxPosition)
    : _authService(authService), _rentals(rentals), _users(users), _notifyBox(font)
{
    _signIn = std::make_unique<signIn>(*this, boxSize, boxPosition, font);
    _signUp = std::make_unique<signUp>(*this, boxSize, boxPosition, font);
    _profile = std::make_unique<profile>(*this, font);
    _settings = std::make_unique<settings>(*this, font);
    _driverLicenseScreen = std::make_unique<driverLicenseScreen>(*this, font);
    _walletScreen = std::make_unique<walletScreen>(*this, font);
    _rentalHistoryScreen = std::make_unique<rentalHistoryScreen>(*this, font);
    _mapEntryScreen = std::make_unique<mapEntryScreen>(*this, font);
    _addressSearchScreen = std::make_unique<addressSearchScreen>(*this, font);
    _interactiveMapScreen = std::make_unique<interactiveMapScreen>(*this, font);
    refreshVehicleReservations();
}

referenceSwitch::~referenceSwitch() = default;

void referenceSwitch::setCurrentUser(std::unique_ptr<User> user)
{
    _currentUser = std::move(user);
    if (_currentUser)
        _language = _currentUser->settings().language;
    refreshVehicleReservations();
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

void referenceSwitch::setMapCenter(double latitude, double longitude)
{
    if (!std::isfinite(latitude) || !std::isfinite(longitude) ||
        latitude < -90.0 || latitude > 90.0 || longitude < -180.0 || longitude > 180.0)
        return;
    _mapCenterLatitude = latitude;
    _mapCenterLongitude = longitude;
    _hasMapCenter = true;
}

bool referenceSwitch::isVehicleRented(int vehicleId) const
{
    if (_rentedVehicleIds.contains(vehicleId))
        return true;
    if (_currentUser)
    {
        const RentalRecord *active = _currentUser->history().current();
        return active && active->vehicleId == vehicleId;
    }
    return false;
}

void referenceSwitch::refreshVehicleReservations()
{
    // Use existing public DB APIs only. This refresh makes active vehicles
    // invisible to every account in this local SQLite database.
    std::unordered_set<int> refreshed;
    try
    {
        const auto users = _users.findAll();
        for (const auto &user : users)
        {
            if (!user)
                continue;
            const ActiveHistory history = _rentals.loadHistory(user->getId());
            if (const RentalRecord *active = history.current())
                refreshed.insert(active->vehicleId);
        }
        _rentedVehicleIds = std::move(refreshed);
    }
    catch (const std::exception &)
    {
        // Keep the last known availability snapshot if SQLite is temporarily unavailable.
    }

    if (_currentUser)
    {
        if (const RentalRecord *active = _currentUser->history().current())
            _rentedVehicleIds.insert(active->vehicleId);
    }
}

bool referenceSwitch::startRental(const VehicleSearchSnapshot &vehicle)
{
    if (!_currentUser)
    {
        notify("No authenticated user", NotifyType::Error);
        setStateWin(STATEWIN::SIGNIN);
        return false;
    }

    refreshVehicleReservations();
    if (vehicle.id <= 0 || !vehicle.available || isVehicleRented(vehicle.id))
    {
        notify("This vehicle is already rented in this session.", NotifyType::Error);
        return false;
    }
    if (vehicle.hourlyRate <= 0.0 || !std::isfinite(vehicle.hourlyRate))
    {
        notify("This vehicle has no configured hourly rate.", NotifyType::Error);
        return false;
    }

    const std::time_t now = std::time(nullptr);
    const std::tm *local = std::localtime(&now);
    const int year = local ? local->tm_year + 1900 : 0;
    if (!_currentUser->license().isValid(year))
    {
        notify("Add a valid driver's license before renting.", NotifyType::Info, 5.f);
        setStateWin(STATEWIN::DRIVER_LICENSE);
        return false;
    }
    if (_currentUser->wallet().balance() <= 0.0)
    {
        notify("Top up your wallet before renting.", NotifyType::Info, 5.f);
        setStateWin(STATEWIN::WALLET);
        return false;
    }
    if (_currentUser->history().hasActive())
    {
        notify("You already have an active rental.", NotifyType::Info, 5.f);
        setStateWin(STATEWIN::RENTAL_HISTORY);
        return false;
    }
    if (!_currentUser->canRent())
    {
        notify("You cannot rent a car with the current account state.", NotifyType::Error, 5.f);
        return false;
    }

    RentalRecord record;
    record.vehicleId = vehicle.id;
    record.start = now;
    record.end = 0;
    record.cost = 0.0;

    try
    {
        _rentals.insert(_currentUser->getId(), record);
        _currentUser->history().add(record);
        _rentedVehicleIds.insert(vehicle.id);
        notify("Rental started successfully.", NotifyType::Success, 4.f);
        return true;
    }
    catch (const std::exception &)
    {
        notify("Could not create rental. Please try again.", NotifyType::Error, 5.f);
        return false;
    }
}

bool referenceSwitch::finishCurrentRental(double hourlyRate)
{
    if (!_currentUser)
        return false;
    const RentalRecord *active = _currentUser->history().current();
    if (!active)
    {
        notify("No active rental to finish.", NotifyType::Info);
        return false;
    }
    if (!(hourlyRate > 0.0) || !std::isfinite(hourlyRate))
    {
        notify("This vehicle has no configured hourly rate.", NotifyType::Error);
        return false;
    }

    const int vehicleId = active->vehicleId;
    const std::time_t now = std::time(nullptr);
    const double seconds = std::max(60.0, std::difftime(now, active->start));
    const double billedMinutes = std::max(1.0, std::ceil(seconds / 60.0));
    const double cost = std::round((hourlyRate * billedMinutes / 60.0) * 100.0) / 100.0;

    if (!_currentUser->wallet().charge(cost))
    {
        notify("Not enough funds to finish this rental.", NotifyType::Error, 5.f);
        setStateWin(STATEWIN::WALLET);
        return false;
    }

    if (!_authService.saveUser(*_currentUser))
    {
        _currentUser->wallet().topUp(cost);
        notify("Could not save wallet balance. Rental was not completed.", NotifyType::Error, 5.f);
        return false;
    }

    try
    {
        if (!_rentals.finishActive(_currentUser->getId(), now, cost))
        {
            _currentUser->wallet().topUp(cost);
            _authService.saveUser(*_currentUser);
            notify("Could not finish rental. Please try again.", NotifyType::Error, 5.f);
            return false;
        }
    }
    catch (const std::exception &)
    {
        _currentUser->wallet().topUp(cost);
        _authService.saveUser(*_currentUser);
        notify("Could not finish rental. Please try again.", NotifyType::Error, 5.f);
        return false;
    }

    _currentUser->history().finish(now, cost);
    _rentedVehicleIds.erase(vehicleId);
    notify("Rental finished. Wallet charged.", NotifyType::Success, 5.f);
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
         stateWin == STATEWIN::WALLET || stateWin == STATEWIN::RENTAL_HISTORY || stateWin == STATEWIN::MAP ||
         stateWin == STATEWIN::ADDRESS_SEARCH || stateWin == STATEWIN::INTERACTIVE_MAP) &&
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
    else if (_state == STATEWIN::INTERACTIVE_MAP && _interactiveMapScreen)
    {
        _interactiveMapScreen->onEnterScreen();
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
    case STATEWIN::ADDRESS_SEARCH:
        _addressSearchScreen->handleEvent(event, window);
        break;
    case STATEWIN::INTERACTIVE_MAP:
        _interactiveMapScreen->handleEvent(event, window);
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
    case STATEWIN::ADDRESS_SEARCH:
        _addressSearchScreen->update();
        break;
    case STATEWIN::INTERACTIVE_MAP:
        _interactiveMapScreen->update();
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
    case STATEWIN::ADDRESS_SEARCH:
        _addressSearchScreen->draw(window);
        break;
    case STATEWIN::INTERACTIVE_MAP:
        _interactiveMapScreen->draw(window);
        break;
    default:
        break;
    }

    _notifyBox.draw(window);
}
