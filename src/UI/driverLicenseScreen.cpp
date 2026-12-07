#include "driverLicenseScreen.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cctype>
#include <ctime>

namespace
{
std::string trim(const std::string &value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

int currentYear()
{
    const std::time_t now = std::time(nullptr);
    const std::tm *local = std::localtime(&now);
    return local ? local->tm_year + 1900 : 2026;
}

bool isValidLicenseNumber(const std::string &number)
{
    if (number.size() < 5)
        return false;
    return std::all_of(number.begin(), number.end(), [](unsigned char ch)
                       { return std::isalnum(ch) || ch == '-' || ch == ' '; });
}

sf::FloatRect removeButtonRect()
{
    return {{uiTheme::ContentLeft + 260.f, 558.f}, {200.f, 46.f}};
}
} // namespace

driverLicenseScreen::driverLicenseScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font),
      _numberInput({732.f, 46.f}, {uiTheme::ContentLeft + 24.f, 294.f}, font),
      _categoriesInput({354.f, 46.f}, {uiTheme::ContentLeft + 24.f, 412.f}, font),
      _expiryInput({354.f, 46.f}, {uiTheme::ContentLeft + 402.f, 412.f}, font)
{
    _numberInput.setPlaceholder("AB 1234567");
    _categoriesInput.setPlaceholder("B, B1");
    _expiryInput.setPlaceholder("2030");

    addButton(font, "Save", 16, {uiTheme::ContentLeft + 24.f, 558.f}, {220.f, 46.f},
              STATEWIN::DRIVER_LICENSE, ButtonStyle::Primary);
}

void driverLicenseScreen::loadFromUser()
{
    const User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _numberInput.setText("");
        _categoriesInput.setText("");
        _expiryInput.setText("");
        updateStatus();
        return;
    }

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
    const User *user = _referenceSwitch.currentUser();
    _hasDocument = user && !user->license().number().empty();
    _isValid = _hasDocument && user->license().isValid(currentYear());

    if (!_hasDocument)
        _statusKey = "Not added";
    else if (_isValid)
        _statusKey = "Valid";
    else
        _statusKey = "Expired";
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
    const std::string categories = trim(_categoriesInput.getText());
    const std::string expiryText = trim(_expiryInput.getText());

    if (!isValidLicenseNumber(number))
    {
        _referenceSwitch.notify("Enter a valid license number (at least 5 characters).", NotifyType::Error);
        return;
    }

    if (categories.empty())
    {
        _referenceSwitch.notify("Enter driving categories, for example B.", NotifyType::Error);
        return;
    }

    int expiryYear = 0;
    try
    {
        std::size_t parsed = 0;
        expiryYear = std::stoi(expiryText, &parsed);
        if (parsed != expiryText.size() || expiryYear < 2000 || expiryYear > 2100)
            throw std::out_of_range("year");
    }
    catch (...)
    {
        _referenceSwitch.notify("Enter a valid expiry year between 2000 and 2100.", NotifyType::Error);
        return;
    }

    const DriverLicense previous = user->license();
    user->license() = DriverLicense(number, categories, expiryYear);
    if (!_referenceSwitch.saveCurrentUser())
    {
        user->license() = previous;
        _referenceSwitch.notify("Could not save driver license.", NotifyType::Error);
        return;
    }

    updateStatus();
    _referenceSwitch.notify("Driver license saved.", NotifyType::Success, 2.5f);
}

void driverLicenseScreen::removeLicense()
{
    User *user = _referenceSwitch.currentUser();
    if (!user || user->license().number().empty())
        return;

    const DriverLicense previous = user->license();
    user->license() = DriverLicense{};
    if (!_referenceSwitch.saveCurrentUser())
    {
        user->license() = previous;
        _referenceSwitch.notify("Could not remove driver license.", NotifyType::Error);
        return;
    }

    loadFromUser();
    _referenceSwitch.notify("Driver license removed.", NotifyType::Info, 2.5f);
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

void driverLicenseScreen::update()
{
    syncLanguage();
    const bool dark = _referenceSwitch.isDarkTheme();
    const std::string &lang = _referenceSwitch.language();
    _numberInput.setTheme(dark);
    _categoriesInput.setTheme(dark);
    _expiryInput.setTheme(dark);
    _numberInput.setLanguage(lang);
    _categoriesInput.setLanguage(lang);
    _expiryInput.setLanguage(lang);
    updateStatus();
}

void driverLicenseScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Enter &&
            (_numberInput.isFocused() || _categoriesInput.isFocused() || _expiryInput.isFocused()))
        {
            saveLicense();
            return;
        }
        if (key->code == sf::Keyboard::Key::Tab)
        {
            if (_numberInput.isFocused())
            {
                _numberInput.setFocus(false);
                _categoriesInput.setFocus(true);
                return;
            }
            if (_categoriesInput.isFocused())
            {
                _categoriesInput.setFocus(false);
                _expiryInput.setFocus(true);
                return;
            }
            if (_expiryInput.isFocused())
            {
                _expiryInput.setFocus(false);
                _numberInput.setFocus(true);
                return;
            }
        }
    }

    _numberInput.handleEvent(event, window);
    _categoriesInput.handleEvent(event, window);
    _expiryInput.handleEvent(event, window);

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            if (_hasDocument && removeButtonRect().contains(pos))
            {
                removeLicense();
                return;
            }
        }
    }

    handleButtonsEvent(event, window);
}

void driverLicenseScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();

    drawSidebar(window, _font, STATEWIN::DRIVER_LICENSE);
    drawHeader(window, _font, "Driver license", "Add your driving document to unlock car rentals");

    // 1. Status Banner Card
    const sf::Vector2f statusPos{uiTheme::ContentLeft, 108.f};
    const sf::Vector2f statusSize{uiTheme::ContentWidth, 92.f};
    uiTheme::drawShadowedCard(window, statusPos, statusSize, 18.f, colors.card, colors.border, 1.f, colors.shadow);

    sf::Text docHeading(_font, localizedString(lang, "Document details"), 17);
    docHeading.setStyle(sf::Text::Bold);
    docHeading.setFillColor(colors.text);
    docHeading.setPosition({statusPos.x + 24.f, statusPos.y + 20.f});
    window.draw(docHeading);

    const User *user = _referenceSwitch.currentUser();
    const std::string summary = _hasDocument
                                    ? (user->license().number() + "  ·  " + user->license().categories() + "  ·  " +
                                       std::to_string(user->license().expiryYear()))
                                    : localizedText(lang, "Not added");
    sf::Text docSummary(_font, uiTheme::utf8(summary), 14);
    docSummary.setFillColor(colors.muted);
    docSummary.setPosition({statusPos.x + 24.f, statusPos.y + 48.f});
    window.draw(docSummary);

    const sf::Color pillBg = !_hasDocument ? colors.cardRaised : (_isValid ? colors.successSoft : colors.warningSoft);
    const sf::Color pillFg = !_hasDocument ? colors.muted : (_isValid ? colors.success : colors.warning);
    uiTheme::drawPill(window, _font, {statusPos.x + statusSize.x - 160.f, statusPos.y + 30.f},
                      localizedString(lang, _statusKey), 13, pillBg, pillFg, 16.f, 7.f);

    // 2. Form Card
    const sf::Vector2f formPos{uiTheme::ContentLeft, 220.f};
    const sf::Vector2f formSize{uiTheme::ContentWidth, 412.f};
    uiTheme::drawShadowedCard(window, formPos, formSize, 20.f, colors.card, colors.border, 1.f, colors.shadow);

    auto drawFieldMeta = [&](float x, float y, const std::string &lblKey, const std::string &hintKey)
    {
        sf::Text lbl(_font, localizedString(lang, lblKey), 14);
        lbl.setStyle(sf::Text::Bold);
        lbl.setFillColor(colors.text);
        lbl.setPosition({x, y});
        window.draw(lbl);

        sf::Text hint(_font, localizedString(lang, hintKey), 12);
        hint.setFillColor(colors.muted);
        hint.setPosition({x, y + 76.f});
        window.draw(hint);
    };

    drawFieldMeta(formPos.x + 24.f, 268.f, "License number", "At least 5 letters or digits");
    drawFieldMeta(formPos.x + 24.f, 386.f, "Categories", "For example: B, B1");
    drawFieldMeta(formPos.x + 402.f, 386.f, "Expiry year", "Four-digit year, e.g. 2030");

    _numberInput.draw(window);
    _categoriesInput.draw(window);
    _expiryInput.draw(window);

    if (_hasDocument)
    {
        const sf::FloatRect r = removeButtonRect();
        const bool hovered = uiTheme::isHovered(window, r);
        roundedRectangle btn(r.size, 12.f);
        btn.setPosition(r.position);
        btn.setFillColor(hovered ? colors.danger : colors.dangerSoft);
        btn.setOutlineThickness(1.f);
        btn.setOutlineColor(colors.danger);
        window.draw(btn);

        sf::Text txt(_font, localizedString(lang, "Remove license"), 15);
        txt.setFillColor(hovered ? colors.accentText : colors.danger);
        uiTheme::centerTextInRect(txt, r);
        window.draw(txt);
    }

    drawButtons(window);
}
