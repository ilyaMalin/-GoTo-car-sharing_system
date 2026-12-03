#pragma once
#include "stateWin.hpp"
#include "user/User.hpp"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>
#include "outBox.hpp"
#include <memory>
#include <string>
#include <unordered_set>

class AuthService;
class TableRental;
class TableUser;
struct VehicleSearchSnapshot;
class signUp;
class signIn;
class profile;
class settings;
class driverLicenseScreen;
class walletScreen;
class rentalHistoryScreen;
class mapEntryScreen;
class addressSearchScreen;
class interactiveMapScreen;

class referenceSwitch
{
private:
    STATEWIN _state = STATEWIN::SIGNIN;
    AuthService &_authService;
    TableRental &_rentals;
    TableUser &_users;
    std::unordered_set<int> _rentedVehicleIds;
    double _mapCenterLatitude = 53.9006;
    double _mapCenterLongitude = 27.5665;
    bool _hasMapCenter = false;
    std::unique_ptr<User> _currentUser;
    std::string _language = "ru";

    std::unique_ptr<signUp> _signUp;
    std::unique_ptr<signIn> _signIn;
    std::unique_ptr<profile> _profile;
    std::unique_ptr<settings> _settings;
    std::unique_ptr<driverLicenseScreen> _driverLicenseScreen;
    std::unique_ptr<walletScreen> _walletScreen;
    std::unique_ptr<rentalHistoryScreen> _rentalHistoryScreen;
    std::unique_ptr<mapEntryScreen> _mapEntryScreen;
    std::unique_ptr<addressSearchScreen> _addressSearchScreen;
    std::unique_ptr<interactiveMapScreen> _interactiveMapScreen;

    outBox _notifyBox;

public:
    referenceSwitch(AuthService &, TableUser &, TableRental &, const sf::Font &, sf::Vector2f, sf::Vector2f);
    ~referenceSwitch();

    AuthService &auth() { return _authService; }
    void setCurrentUser(std::unique_ptr<User> user);
    User *currentUser() { return _currentUser.get(); }
    const User *currentUser() const { return _currentUser.get(); }
    const std::string &language() const { return _currentUser ? _currentUser->settings().language : _language; }

    bool saveCurrentUser();
    bool startRental(const VehicleSearchSnapshot &vehicle);
    bool finishCurrentRental(double hourlyRate);
    bool isVehicleRented(int vehicleId) const;
    void refreshVehicleReservations();

    void setMapCenter(double latitude, double longitude);
    bool hasMapCenter() const { return _hasMapCenter; }
    double mapCenterLatitude() const { return _mapCenterLatitude; }
    double mapCenterLongitude() const { return _mapCenterLongitude; }
    bool isDarkTheme() const;
    sf::Color backgroundColor() const;

    void notify(const std::string &, NotifyType = NotifyType::Error, float = 3.5f);

    void setStateWin(STATEWIN);
    void handleEvent(const sf::Event &, const sf::RenderWindow &);
    void update();
    void draw(sf::RenderWindow &) const;
};
