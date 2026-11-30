#include "settings.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"
#include "user/UserValidator.hpp"
#include "Localization.hpp"

#include <SFML/Window/Mouse.hpp>
#include <string>

namespace
{
    sf::Color primaryTextColor(bool dark)
    {
        return dark ? sf::Color{235, 240, 248} : sf::Color{35, 45, 60};
    }
    sf::Color secondaryTextColor(bool dark)
    {
        return dark ? sf::Color{172, 184, 201} : sf::Color{105, 116, 132};
    }
}

settings::settings(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _title(font, "Settings", 58),
      _subtitle(font, "Manage your preferences", 23),
      _preferencesCard({640.f, 470.f}, 24.f),
      _accountCard({640.f, 285.f}, 24.f),
      _languageControl({140.f, 52.f}, 16.f),
      _notificationsTrack({88.f, 42.f}, 21.f),
      _themeTrack({88.f, 42.f}, 21.f),
      _notificationsKnob(15.f),
      _themeKnob(15.f),
      _dividerOne({580.f, 1.5f}),
      _dividerTwo({580.f, 1.5f}),
      _preferencesHeading(font, "Preferences", 30),
      _languageLabel(font, "Language", 25),
      _languageDescription(font, "Choose your preferred language", 18),
      _languageValue(font, "RU", 21),
      _notificationsLabel(font, "Notifications", 25),
      _notificationsDescription(font, "Allow application notifications", 18),
      _themeLabel(font, "Dark theme", 25),
      _themeDescription(font, "Use a darker application appearance", 18),
      _accountHeading(font, "Account", 25),
      _accountInfo(font, "Your account information", 18),
      _phoneLabel(font, "Phone", 20),
      _emailLabel(font, "Email address", 18)
{
    _title.setPosition({80.f, 55.f});
    _subtitle.setPosition({84.f, 126.f});

    _preferencesCard.setPosition({80.f, 190.f});
    _accountCard.setPosition({80.f, 680.f});

    _preferencesHeading.setPosition({112.f, 216.f});

    _languageLabel.setPosition({112.f, 282.f});
    _languageDescription.setPosition({112.f, 321.f});
    _languageControl.setPosition({550.f, 290.f});
    _languageControl.setOutlineThickness(1.5f);
    _languageValue.setFillColor(sf::Color::White);

    _dividerOne.setPosition({110.f, 370.f});

    _notificationsLabel.setPosition({112.f, 400.f});
    _notificationsDescription.setPosition({112.f, 439.f});
    _notificationsTrack.setPosition({618.f, 410.f});
    _notificationsKnob.setOrigin({15.f, 15.f});

    _dividerTwo.setPosition({110.f, 500.f});

    _themeLabel.setPosition({112.f, 530.f});
    _themeDescription.setPosition({112.f, 569.f});
    _themeTrack.setPosition({618.f, 540.f});
    _themeKnob.setOrigin({15.f, 15.f});

    _accountHeading.setPosition({112.f, 695.f});
    _accountInfo.setPosition({112.f, 733.f});
    _phoneLabel.setPosition({112.f, 780.f});
    _emailLabel.setPosition({112.f, 840.f});

    _phoneInput = std::make_unique<inputBox>(sf::Vector2f{390.f, 48.f}, sf::Vector2f{290.f, 765.f}, font);
    _emailInput = std::make_unique<inputBox>(sf::Vector2f{390.f, 48.f}, sf::Vector2f{290.f, 825.f}, font);

    addButton(font, "Save contact details", 18, {465.f, 890.f}, {220.f, 50.f}, STATEWIN::SETTINGS);
    addButton(font, "Back to profile", 22, {80.f, 990.f}, {640.f, 60.f}, STATEWIN::PROFILE);

    applyLanguage();
    refreshFromUser();
}

void settings::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Settings"));
    _subtitle.setString(localizedString(language, "Manage your preferences"));
    _preferencesHeading.setString(localizedString(language, "Preferences"));
    _languageLabel.setString(localizedString(language, "Language"));
    _languageDescription.setString(localizedString(language, "Choose your preferred language"));
    _notificationsLabel.setString(localizedString(language, "Notifications"));
    _notificationsDescription.setString(localizedString(language, "Allow application notifications"));
    _themeLabel.setString(localizedString(language, "Dark theme"));
    _themeDescription.setString(localizedString(language, "Use a darker application appearance"));
    _accountHeading.setString(localizedString(language, "Account"));
    _phoneLabel.setString(localizedString(language, "Phone"));
    _emailLabel.setString(localizedString(language, "Email address"));
}

void settings::refreshFromUser()
{
    const User *user = _referenceSwitch.currentUser();
    const std::string &language = _referenceSwitch.language();
    if (!user)
    {
        _languageValue.setString("RU");
        _accountInfo.setString(localizedString(language, "No authenticated user"));
        _notificationsTrack.setFillColor({148, 163, 184});
        _themeTrack.setFillColor({148, 163, 184});
        _notificationsKnob.setPosition({649.f, 431.f});
        _themeKnob.setPosition({649.f, 561.f});
        return;
    }

    const UserSettings &userSettings = user->settings();
    _languageValue.setString(userSettings.language == "ru" ? "RU" : "EN");

    _notificationsTrack.setFillColor(
        userSettings.notifications ? sf::Color{37, 147, 105} : sf::Color{148, 163, 184});
    _notificationsKnob.setPosition({userSettings.notifications ? 692.f : 649.f, 431.f});

    _themeTrack.setFillColor(
        userSettings.darkTheme ? sf::Color{37, 110, 190} : sf::Color{148, 163, 184});
    _themeKnob.setPosition({userSettings.darkTheme ? 692.f : 649.f, 561.f});

    const std::string accountLine = localizedText(language, "Login: ") + user->getLogin() +
                                    "    |    " + localizedText(language, "Account ID: ") + std::to_string(user->getId());
    _accountInfo.setString(sf::String::fromUtf8(accountLine.begin(), accountLine.end()));
}

void settings::loadContactFields()
{
    const User *user = _referenceSwitch.currentUser();
    const int id = user ? user->getId() : -1;
    if (id == _loadedUserId)
        return;

    _loadedUserId = id;
    _phoneInput->setText(user ? user->profile().phone() : std::string{});
    _emailInput->setText(user ? user->profile().email() : std::string{});
}

bool settings::persistSettings()
{
    if (_referenceSwitch.saveCurrentUser())
        return true;

    _referenceSwitch.notify("Could not save settings. Please try again.", NotifyType::Error);
    refreshFromUser();
    return false;
}

void settings::saveContactDetails()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _referenceSwitch.setStateWin(STATEWIN::SIGNIN);
        return;
    }

    const std::string phone = _phoneInput->getText();
    const std::string email = _emailInput->getText();

    if (!phone.empty() && !UserValidator::isValidPhone(phone))
    {
        _referenceSwitch.notify("Invalid phone number. Use + and 9-15 digits.", NotifyType::Error);
        return;
    }
    if (!email.empty() && !UserValidator::isValidEmail(email))
    {
        _referenceSwitch.notify("Invalid email address.", NotifyType::Error);
        return;
    }

    const std::string oldPhone = user->profile().phone();
    const std::string oldEmail = user->profile().email();

    if (!user->profile().setPhone(phone) || !user->profile().setEmail(email))
    {
        user->profile().setPhone(oldPhone);
        user->profile().setEmail(oldEmail);
        _referenceSwitch.notify("Invalid email address.", NotifyType::Error);
        return;
    }

    if (!_referenceSwitch.saveCurrentUser())
    {
        user->profile().setPhone(oldPhone);
        user->profile().setEmail(oldEmail);
        _phoneInput->setText(oldPhone);
        _emailInput->setText(oldEmail);
        _referenceSwitch.notify("Could not save settings. Please try again.", NotifyType::Error);
        return;
    }

    _phoneInput->setFocus(false);
    _emailInput->setFocus(false);
    _referenceSwitch.notify("Contacts saved.", NotifyType::Success, 2.5f);
}

void settings::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const sf::Color cardColor = dark ? sf::Color{37, 47, 63} : sf::Color{255, 255, 255};
    const sf::Color outlineColor = dark ? sf::Color{64, 78, 99} : sf::Color{220, 225, 232};
    const sf::Color primaryText = primaryTextColor(dark);
    const sf::Color secondaryText = secondaryTextColor(dark);

    auto preferencesCard = _preferencesCard;
    preferencesCard.setFillColor(cardColor);
    preferencesCard.setOutlineThickness(1.5f);
    preferencesCard.setOutlineColor(outlineColor);
    window.draw(preferencesCard);

    auto accountCard = _accountCard;
    accountCard.setFillColor(cardColor);
    accountCard.setOutlineThickness(1.5f);
    accountCard.setOutlineColor(outlineColor);
    window.draw(accountCard);

    auto drawPrimary = [&](const sf::Text &source)
    {
        auto text = source;
        text.setFillColor(primaryText);
        window.draw(text);
    };
    auto drawSecondary = [&](const sf::Text &source)
    {
        auto text = source;
        text.setFillColor(secondaryText);
        window.draw(text);
    };

    drawPrimary(_title);
    drawSecondary(_subtitle);
    drawPrimary(_preferencesHeading);
    drawPrimary(_languageLabel);
    drawSecondary(_languageDescription);

    auto languageControl = _languageControl;
    languageControl.setFillColor({37, 110, 190});
    languageControl.setOutlineColor({37, 110, 190});
    window.draw(languageControl);
    auto languageValue = _languageValue;
    languageValue.setFillColor(sf::Color::White);
    const auto languageBounds = languageValue.getLocalBounds();
    languageValue.setPosition({550.f + (140.f - languageBounds.size.x) / 2.f - languageBounds.position.x,
                               290.f + (52.f - languageBounds.size.y) / 2.f - languageBounds.position.y});
    window.draw(languageValue);

    auto dividerOne = _dividerOne;
    dividerOne.setFillColor(outlineColor);
    window.draw(dividerOne);

    drawPrimary(_notificationsLabel);
    drawSecondary(_notificationsDescription);
    window.draw(_notificationsTrack);
    window.draw(_notificationsKnob);

    auto dividerTwo = _dividerTwo;
    dividerTwo.setFillColor(outlineColor);
    window.draw(dividerTwo);

    drawPrimary(_themeLabel);
    drawSecondary(_themeDescription);
    window.draw(_themeTrack);
    window.draw(_themeKnob);

    drawPrimary(_accountHeading);
    drawSecondary(_accountInfo);
    drawPrimary(_phoneLabel);
    drawPrimary(_emailLabel);
    _phoneInput->draw(window);
    _emailInput->draw(window);

    drawButtons(window);
}

void settings::update()
{
    syncLanguage();
    const std::string language = _referenceSwitch.language();
    if (_settingsLanguage != language)
    {
        _settingsLanguage = language;
        applyLanguage();
    }

    refreshFromUser();
    loadContactFields();

    const bool dark = _referenceSwitch.isDarkTheme();
    _phoneInput->setTheme(dark);
    _emailInput->setTheme(dark);
    _phoneInput->setColor();
    _emailInput->setColor();
}

void settings::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::SETTINGS)
    {
        saveContactDetails();
        return;
    }
    if (target == STATEWIN::PROFILE)
    {
        _loadedUserId = -1; // Discard unsaved edits when leaving Settings.
        loadContactFields();
    }
    display::handleButtonAction(target);
}

void settings::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleButtonsEvent(event, window))
        return;

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f mousePosition = window.mapPixelToCoords(mouse->position);
            _phoneInput->setFocus(_phoneInput->getBoxBorder().contains(mousePosition));
            _emailInput->setFocus(_emailInput->getBoxBorder().contains(mousePosition));
        }
    }

    _phoneInput->handleEvent(event);
    _emailInput->handleEvent(event);

    const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>();
    if (!mouse || mouse->button != sf::Mouse::Button::Left)
        return;

    const sf::Vector2f mousePosition = window.mapPixelToCoords(mouse->position);
    User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _referenceSwitch.setStateWin(STATEWIN::SIGNIN);
        return;
    }

    UserSettings &userSettings = user->settings();
    if (_languageControl.getGlobalBounds().contains(mousePosition))
    {
        const std::string previous = userSettings.language;
        userSettings.language = previous == "ru" ? "en" : "ru";
        if (persistSettings())
        {
            _referenceSwitch.notify("Language preference saved.", NotifyType::Success, 2.0f);
        }
        else
        {
            userSettings.language = previous;
        }
        return;
    }

    if (_notificationsTrack.getGlobalBounds().contains(mousePosition))
    {
        const bool previous = userSettings.notifications;
        userSettings.notifications = !previous;
        if (!persistSettings())
        {
            userSettings.notifications = previous;
            return;
        }
        if (userSettings.notifications)
            _referenceSwitch.notify("Notifications enabled.", NotifyType::Success, 2.0f);
        return;
    }

    if (_themeTrack.getGlobalBounds().contains(mousePosition))
    {
        const bool previous = userSettings.darkTheme;
        userSettings.darkTheme = !previous;
        if (!persistSettings())
        {
            userSettings.darkTheme = previous;
            return;
        }
        _referenceSwitch.notify("Theme updated.", NotifyType::Success, 2.0f);
        return;
    }
}
