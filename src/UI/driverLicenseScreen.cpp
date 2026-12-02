#include "driverLicenseScreen.hpp"

#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"

#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <string>

namespace
{
    sf::Color primaryTextColor(bool dark)
    {
        return uiTheme::palette(dark).text;
    }

    sf::Color secondaryTextColor(bool dark)
    {
        return uiTheme::palette(dark).muted;
    }

    sf::Color cardColor(bool dark)
    {
        return uiTheme::palette(dark).card;
    }

    sf::Color outlineColor(bool dark)
    {
        return uiTheme::palette(dark).border;
    }

    sf::String utf8(const std::string &value)
    {
        return sf::String::fromUtf8(value.begin(), value.end());
    }

    std::string trim(const std::string &value)
    {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return {};
        const auto last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    std::string normalizeCategories(const std::string &value)
    {
        std::string result;
        result.reserve(value.size());
        bool previousSpace = true;

        for (unsigned char c : value)
        {
            if (std::isalpha(c))
            {
                result.push_back(static_cast<char>(std::toupper(c)));
                previousSpace = false;
            }
            else if (std::isdigit(c))
            {
                result.push_back(static_cast<char>(c));
                previousSpace = false;
            }
            else if (c == ',')
            {
                if (!result.empty() && result.back() != ' ')
                {
                    result.push_back(',');
                    result.push_back(' ');
                    previousSpace = true;
                }
            }
            else if (c == '/' || c == '-')
            {
                if (!result.empty() && result.back() != ' ')
                    result.push_back(static_cast<char>(c));
                previousSpace = false;
            }
            else if (std::isspace(c))
            {
                if (!previousSpace && !result.empty())
                    result.push_back(' ');
                previousSpace = true;
            }
        }

        return trim(result);
    }

    bool validDocumentNumber(const std::string &number)
    {
        if (number.size() < 4 || number.size() > 32)
            return false;

        bool hasAlphaNumeric = false;
        for (unsigned char c : number)
        {
            if (std::isalnum(c))
            {
                hasAlphaNumeric = true;
                continue;
            }
            if (c != ' ' && c != '-' && c != '/')
                return false;
        }
        return hasAlphaNumeric;
    }

    bool validCategories(const std::string &categories)
    {
        if (categories.empty())
            return false;

        return std::any_of(categories.begin(), categories.end(), [](unsigned char c)
                           { return std::isalpha(c) != 0; });
    }

    int currentYear()
    {
        const std::time_t now = std::time(nullptr);
        const std::tm *local = std::localtime(&now);
        return local ? local->tm_year + 1900 : 2026;
    }
}

driverLicenseScreen::driverLicenseScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _title(font, "Driver license", 58),
      _subtitle(font, "Add your driving document to unlock car rentals", 23),
      _card({640.f, 690.f}, 24.f),
      _statusPill({250.f, 40.f}, 18.f),
      _removeButton({250.f, 54.f}, 16.f),
      _cardHeading(font, "License details", 29),
      _statusText(font, "Not added", 16),
      _numberLabel(font, "Document number", 21),
      _categoriesLabel(font, "Categories", 21),
      _expiryLabel(font, "Expiry year", 21),
      _numberHint(font, "Use letters, numbers, spaces, - or /", 16),
      _categoriesHint(font, "For example: B, C or BE", 16),
      _expiryHint(font, "Enter the year shown on your license", 16),
      _removeButtonText(font, "Remove license", 17),
      _numberInput({576.f, 58.f}, {112.f, 405.f}, font),
      _categoriesInput({576.f, 58.f}, {112.f, 555.f}, font),
      _expiryInput({250.f, 58.f}, {112.f, 705.f}, font),
      _screenLanguage(refSwitch.language())
{
    _title.setPosition({80.f, 55.f});
    _subtitle.setPosition({84.f, 126.f});

    _card.setPosition({80.f, 190.f});
    _cardHeading.setPosition({112.f, 222.f});

    _statusPill.setPosition({438.f, 215.f});
    _statusPill.setOutlineThickness(0.f);
    _statusText.setPosition({538.f, 224.f});

    _numberLabel.setPosition({112.f, 350.f});
    _numberHint.setPosition({112.f, 470.f});
    _categoriesLabel.setPosition({112.f, 500.f});
    _categoriesHint.setPosition({112.f, 620.f});
    _expiryLabel.setPosition({112.f, 650.f});
    _expiryHint.setPosition({390.f, 720.f});

    _removeButton.setPosition({112.f, 790.f});
    _removeButton.setOutlineThickness(1.5f);

    addButton(font, "Save license", 19, {438.f, 790.f}, {250.f, 54.f}, STATEWIN::DRIVER_LICENSE);
    addButton(font, "Back to profile", 22, {80.f, 920.f}, {640.f, 60.f}, STATEWIN::PROFILE);

    applyLanguage();
    updateStatus();
}

void driverLicenseScreen::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Driver license"));
    _subtitle.setString(localizedString(language, "Add your driving document to unlock car rentals"));
    _cardHeading.setString(localizedString(language, "License details"));
    _numberLabel.setString(localizedString(language, "Document number"));
    _categoriesLabel.setString(localizedString(language, "Categories"));
    _expiryLabel.setString(localizedString(language, "Expiry year"));
    _numberHint.setString(localizedString(language, "Use letters, numbers, spaces, - or /"));
    _categoriesHint.setString(localizedString(language, "For example: B, C or BE"));
    _expiryHint.setString(localizedString(language, "Enter the year shown on your license"));
    _removeButtonText.setString(localizedString(language, "Remove license"));
    const auto removeBounds = _removeButtonText.getLocalBounds();
    _removeButtonText.setPosition({112.f + (250.f - removeBounds.size.x) / 2.f - removeBounds.position.x,
                                   790.f + (54.f - removeBounds.size.y) / 2.f - removeBounds.position.y});
    _screenLanguage = language;
    updateStatus();
}

void driverLicenseScreen::loadFromUser()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
        return;

    const DriverLicense &license = user->license();
    _numberInput.setText(license.number());
    _categoriesInput.setText(license.categories());
    _expiryInput.setText(license.expiryYear() > 0 ? std::to_string(license.expiryYear()) : "");

    updateStatus();
}

void driverLicenseScreen::onEnter()
{
    loadFromUser();
    _numberInput.setFocus(false);
    _categoriesInput.setFocus(false);
    _expiryInput.setFocus(false);
}

void driverLicenseScreen::updateStatus()
{
    const bool dark = _referenceSwitch.isDarkTheme();
    User *user = _referenceSwitch.currentUser();
    bool hasDocument = user && !user->license().number().empty();
    bool valid = hasDocument && user->license().isValid(currentYear());

    if (!hasDocument)
    {
        _statusPill.setFillColor(dark ? sf::Color{72, 83, 101} : sf::Color{238, 242, 247});
        _statusText.setFillColor(dark ? sf::Color{210, 218, 230} : sf::Color{100, 112, 128});
        _statusText.setString(localizedString(_referenceSwitch.language(), "Not added"));
    }
    else if (valid)
    {
        _statusPill.setFillColor({29, 132, 93});
        _statusText.setFillColor(sf::Color::White);
        _statusText.setString(localizedString(_referenceSwitch.language(), "License valid"));
    }
    else
    {
        _statusPill.setFillColor({177, 71, 75});
        _statusText.setFillColor(sf::Color::White);
        _statusText.setString(localizedString(_referenceSwitch.language(), "License expired"));
    }

    _statusText.setCharacterSize(_referenceSwitch.language() == "ru" ? 14u : 16u);
    const auto bounds = _statusText.getLocalBounds();
    _statusText.setPosition({438.f + (250.f - bounds.size.x) / 2.f - bounds.position.x,
                             215.f + (40.f - bounds.size.y) / 2.f - bounds.position.y});
}

void driverLicenseScreen::saveLicense()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _referenceSwitch.notify("No authenticated user", NotifyType::Error);
        return;
    }

    const std::string number = trim(_numberInput.getText());
    const std::string categories = normalizeCategories(_categoriesInput.getText());
    const std::string yearText = trim(_expiryInput.getText());

    if (!validDocumentNumber(number))
    {
        _referenceSwitch.notify("Enter a valid document number (4-32 characters).", NotifyType::Error);
        return;
    }
    if (!validCategories(categories))
    {
        _referenceSwitch.notify("Enter at least one license category.", NotifyType::Error);
        return;
    }
    if (yearText.size() != 4 || !std::all_of(yearText.begin(), yearText.end(), [](unsigned char c)
                                             { return std::isdigit(c) != 0; }))
    {
        _referenceSwitch.notify("Enter a four-digit expiry year.", NotifyType::Error);
        return;
    }

    const int expiryYear = std::stoi(yearText);
    if (expiryYear < 1900)
    {
        _referenceSwitch.notify("Expiry year must be a valid year.", NotifyType::Error);
        return;
    }

    const DriverLicense previous = user->license();
    user->license() = DriverLicense(number, categories, expiryYear);
    if (!_referenceSwitch.saveCurrentUser())
    {
        user->license() = previous;
        _referenceSwitch.notify("Could not save license. Please try again.", NotifyType::Error);
        return;
    }

    updateStatus();
    _referenceSwitch.notify("License information saved.", NotifyType::Success, 2.5f);
    _referenceSwitch.setStateWin(STATEWIN::PROFILE);
}

void driverLicenseScreen::removeLicense()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
        return;

    const DriverLicense previous = user->license();
    user->license() = DriverLicense{};
    if (!_referenceSwitch.saveCurrentUser())
    {
        user->license() = previous;
        _referenceSwitch.notify("Could not save license. Please try again.", NotifyType::Error);
        return;
    }

    _numberInput.setText("");
    _categoriesInput.setText("");
    _expiryInput.setText("");
    updateStatus();
    _referenceSwitch.notify("License removed.", NotifyType::Success, 2.5f);
    _referenceSwitch.setStateWin(STATEWIN::PROFILE);
}

void driverLicenseScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const sf::Color primary = primaryTextColor(dark);
    const sf::Color secondary = secondaryTextColor(dark);

    auto card = _card;
    card.setFillColor(cardColor(dark));
    card.setOutlineThickness(1.5f);
    card.setOutlineColor(outlineColor(dark));
    window.draw(card);

    auto title = _title;
    title.setFillColor(primary);
    window.draw(title);
    auto subtitle = _subtitle;
    subtitle.setFillColor(secondary);
    window.draw(subtitle);
    auto heading = _cardHeading;
    heading.setFillColor(primary);
    window.draw(heading);

    window.draw(_statusPill);
    window.draw(_statusText);

    for (const sf::Text *text : {&_numberLabel, &_categoriesLabel, &_expiryLabel})
    {
        auto copy = *text;
        copy.setFillColor(primary);
        window.draw(copy);
    }
    for (const sf::Text *text : {&_numberHint, &_categoriesHint, &_expiryHint})
    {
        auto copy = *text;
        copy.setFillColor(secondary);
        window.draw(copy);
    }

    _numberInput.draw(window);
    _categoriesInput.draw(window);
    _expiryInput.draw(window);

    auto removeButton = _removeButton;
    removeButton.setFillColor(dark ? sf::Color{54, 44, 53} : sf::Color{255, 246, 246});
    removeButton.setOutlineColor(dark ? sf::Color{132, 75, 82} : sf::Color{230, 190, 193});
    window.draw(removeButton);
    auto removeText = _removeButtonText;
    removeText.setFillColor(dark ? sf::Color{245, 170, 175} : sf::Color{177, 71, 75});
    window.draw(removeText);

    drawButtons(window);
}

void driverLicenseScreen::update()
{
    syncLanguage();
    if (_screenLanguage != _referenceSwitch.language())
        applyLanguage();

    const bool dark = _referenceSwitch.isDarkTheme();
    _numberInput.setTheme(dark);
    _categoriesInput.setTheme(dark);
    _expiryInput.setTheme(dark);
    _numberInput.setColor();
    _categoriesInput.setColor();
    _expiryInput.setColor();
    updateStatus();
}

void driverLicenseScreen::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::DRIVER_LICENSE)
    {
        saveLicense();
        return;
    }
    display::handleButtonAction(target);
}

void driverLicenseScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f position = window.mapPixelToCoords(mouse->position);
            if (_removeButton.getGlobalBounds().contains(position))
            {
                removeLicense();
                return;
            }

            _numberInput.setFocus(_numberInput.getBoxBorder().contains(position));
            _categoriesInput.setFocus(_categoriesInput.getBoxBorder().contains(position));
            _expiryInput.setFocus(_expiryInput.getBoxBorder().contains(position));
        }
    }

    if (handleButtonsEvent(event, window))
        return;

    _numberInput.handleEvent(event);
    _categoriesInput.handleEvent(event);
    _expiryInput.handleEvent(event);
}
