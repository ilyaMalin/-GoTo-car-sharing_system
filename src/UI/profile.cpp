#include "profile.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>

profile::profile(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font)
{
    // Hero buttons
    addButton(font, "Open map", 15, {686.f, 152.f}, {172.f, 44.f}, STATEWIN::INTERACTIVE_MAP, ButtonStyle::Secondary);
    addButton(font, "Search address", 15, {870.f, 152.f}, {172.f, 44.f}, STATEWIN::ADDRESS_SEARCH, ButtonStyle::Secondary);

    // Personal info quick edit
    addButton(font, "Manage", 14, {924.f, 309.f}, {116.f, 40.f}, STATEWIN::SETTINGS, ButtonStyle::Secondary);

    // Bento card action buttons
    addButton(font, "Top up", 15, {308.f, 530.f}, {332.f, 40.f}, STATEWIN::WALLET, ButtonStyle::Primary);
    addButton(font, "Manage license", 15, {708.f, 530.f}, {332.f, 40.f}, STATEWIN::DRIVER_LICENSE, ButtonStyle::Secondary);
    addButton(font, "View history", 15, {308.f, 726.f}, {332.f, 40.f}, STATEWIN::RENTAL_HISTORY, ButtonStyle::Secondary);
    addButton(font, "Open Settings", 15, {708.f, 726.f}, {332.f, 40.f}, STATEWIN::SETTINGS, ButtonStyle::Secondary);

    setUser(nullptr);
}

void profile::setUser(const User *user)
{
    const std::string &lang = _referenceSwitch.language();
    if (!user)
    {
        _displayName = "Guest";
        _phoneText = localizedText(lang, "Not specified");
        _emailText = localizedText(lang, "Not specified");
        _balanceText = "0.00 BYN";
        _licenseAdded = false;
        _licenseValid = false;
        _licenseStatusKey = "Not added";
        _licenseLine1 = localizedText(lang, "Not added");
        _licenseLine2 = localizedText(lang, "Add your driving document to unlock car rentals");
        _historyLine1 = localizedText(lang, "Completed trips: ") + "0";
        _historyLine2 = localizedText(lang, "Spent: ") + "0.00 BYN";
        _settingsLine1 = localizedText(lang, "Language: ") + "RU  ·  " + localizedText(lang, "Theme") + ": " + localizedText(lang, "Light");
        _settingsLine2 = localizedText(lang, "Notifications: ") + localizedText(lang, "On");
        return;
    }

    const std::string fullName = user->profile().fullName();
    _displayName = (fullName.empty() || fullName == " ") ? user->getLogin() : fullName;
    _phoneText = user->profile().phone().empty() ? localizedText(lang, "Not specified") : user->profile().phone();
    _emailText = user->profile().email().empty() ? localizedText(lang, "Not specified") : user->profile().email();

    std::ostringstream bal;
    bal << std::fixed << std::setprecision(2) << user->wallet().balance() << " BYN";
    _balanceText = bal.str();

    _licenseAdded = !user->license().number().empty();
    if (!_licenseAdded)
    {
        _licenseValid = false;
        _licenseStatusKey = "Not added";
        _licenseLine1 = localizedText(lang, "Not added");
        _licenseLine2 = localizedText(lang, "Add your driving document to unlock car rentals");
    }
    else
    {
        const std::time_t now = std::time(nullptr);
        const std::tm *local = std::localtime(&now);
        const int year = local ? local->tm_year + 1900 : 2026;
        _licenseValid = user->license().isValid(year);
        _licenseStatusKey = _licenseValid ? "Valid" : "Expired";
        _licenseLine1 = localizedText(lang, "Categories: ") + user->license().categories();
        _licenseLine2 = localizedText(lang, "Expires: ") + std::to_string(user->license().expiryYear());
    }

    const auto &records = user->history().records();
    const auto completed = static_cast<std::size_t>(std::count_if(records.begin(), records.end(),
                                                                  [](const RentalRecord &r) { return !r.active(); }));
    std::ostringstream hist2;
    hist2 << localizedText(lang, "Spent: ") << std::fixed << std::setprecision(2)
          << user->history().totalSpent() << " BYN";
    _historyLine1 = localizedText(lang, "Completed trips: ") + std::to_string(completed);
    _historyLine2 = hist2.str();

    _settingsLine1 = localizedText(lang, "Language: ") + (user->settings().language == "ru" ? "RU" : "EN") +
                     "  ·  " + localizedText(lang, "Theme") + ": " +
                     localizedText(lang, user->settings().darkTheme ? "Dark" : "Light");
    _settingsLine2 = localizedText(lang, "Notifications: ") +
                     localizedText(lang, user->settings().notifications ? "On" : "Off");
}

void profile::update()
{
    syncLanguage();
    setUser(_referenceSwitch.currentUser());
}

void profile::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;
    handleButtonsEvent(event, window);
}

void profile::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();

    drawSidebar(window, _font, STATEWIN::PROFILE);
    drawHeader(window, _font, "My Profile", "Overview");

    // 1. Hero Banner Card
    const sf::Vector2f heroPos{uiTheme::ContentLeft, 108.f};
    const sf::Vector2f heroSize{uiTheme::ContentWidth, 136.f};
    uiTheme::drawShadowedCard(window, heroPos, heroSize, 20.f,
                              colors.accent, colors.accent, 0.f, colors.shadow);

    sf::Text heroTitle(_font, localizedString(lang, "Find your next ride"), 22);
    heroTitle.setStyle(sf::Text::Bold);
    heroTitle.setFillColor(colors.accentText);
    heroTitle.setPosition({heroPos.x + 28.f, heroPos.y + 34.f});
    window.draw(heroTitle);

    sf::Text heroDesc(_font, localizedString(lang, "Explore nearby cars on the interactive map"), 14);
    sf::Color softWhite = colors.accentText;
    softWhite.a = 215;
    heroDesc.setFillColor(softWhite);
    heroDesc.setPosition({heroPos.x + 28.f, heroPos.y + 68.f});
    window.draw(heroDesc);

    // 2. Personal Information Card
    const sf::Vector2f infoPos{uiTheme::ContentLeft, 264.f};
    const sf::Vector2f infoSize{uiTheme::ContentWidth, 128.f};
    uiTheme::drawShadowedCard(window, infoPos, infoSize, 18.f,
                              colors.card, colors.border, 1.f, colors.shadow);

    sf::CircleShape avatar(30.f);
    avatar.setPosition({infoPos.x + 24.f, infoPos.y + 34.f});
    avatar.setFillColor(colors.accentSoft);
    window.draw(avatar);

    std::string initial = "?";
    if (!_displayName.empty())
        initial = std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(_displayName[0]))));
    sf::Text avatarChar(_font, uiTheme::utf8(initial), 24);
    avatarChar.setStyle(sf::Text::Bold);
    avatarChar.setFillColor(colors.accent);
    uiTheme::centerTextInRect(avatarChar, avatar.getGlobalBounds());
    window.draw(avatarChar);

    sf::Text infoHeading(_font, localizedString(lang, "Personal information"), 13);
    infoHeading.setFillColor(colors.muted);
    infoHeading.setPosition({infoPos.x + 104.f, infoPos.y + 22.f});
    window.draw(infoHeading);

    sf::Text userName(_font, uiTheme::utf8(_displayName), 21);
    userName.setStyle(sf::Text::Bold);
    userName.setFillColor(colors.text);
    userName.setPosition({infoPos.x + 104.f, infoPos.y + 42.f});
    window.draw(userName);

    const std::string contactLine =
        localizedText(lang, "Phone: ") + _phoneText + "   ·   " +
        localizedText(lang, "Email: ") + _emailText;
    sf::Text contactText(_font, uiTheme::utf8(contactLine), 14);
    contactText.setFillColor(colors.muted);
    contactText.setPosition({infoPos.x + 104.f, infoPos.y + 76.f});
    window.draw(contactText);

    // 3. Bento 2x2 Grid
    const float cardW = 380.f;
    const float cardH = 176.f;
    const sf::Vector2f walletPos{uiTheme::ContentLeft, 412.f};
    const sf::Vector2f licensePos{uiTheme::ContentLeft + cardW + 20.f, 412.f};
    const sf::Vector2f historyPos{uiTheme::ContentLeft, 608.f};
    const sf::Vector2f settingsPos{uiTheme::ContentLeft + cardW + 20.f, 608.f};

    // Wallet Card
    uiTheme::drawShadowedCard(window, walletPos, {cardW, cardH}, 18.f, colors.card, colors.border, 1.f, colors.shadow);
    sf::Text wTitle(_font, localizedString(lang, "Wallet"), 16);
    wTitle.setStyle(sf::Text::Bold);
    wTitle.setFillColor(colors.text);
    wTitle.setPosition({walletPos.x + 24.f, walletPos.y + 20.f});
    window.draw(wTitle);

    sf::Text wBal(_font, uiTheme::utf8(_balanceText), 28);
    wBal.setStyle(sf::Text::Bold);
    wBal.setFillColor(colors.accent);
    wBal.setPosition({walletPos.x + 24.f, walletPos.y + 52.f});
    window.draw(wBal);

    sf::Text wSub(_font, localizedString(lang, "Available for trips"), 13);
    wSub.setFillColor(colors.muted);
    wSub.setPosition({walletPos.x + 24.f, walletPos.y + 88.f});
    window.draw(wSub);

    // Driver License Card
    uiTheme::drawShadowedCard(window, licensePos, {cardW, cardH}, 18.f, colors.card, colors.border, 1.f, colors.shadow);
    sf::Text lTitle(_font, localizedString(lang, "Driver license"), 16);
    lTitle.setStyle(sf::Text::Bold);
    lTitle.setFillColor(colors.text);
    lTitle.setPosition({licensePos.x + 24.f, licensePos.y + 20.f});
    window.draw(lTitle);

    const sf::Color pillBg = !_licenseAdded ? colors.cardRaised : (_licenseValid ? colors.successSoft : colors.warningSoft);
    const sf::Color pillFg = !_licenseAdded ? colors.muted : (_licenseValid ? colors.success : colors.warning);
    uiTheme::drawPill(window, _font, {licensePos.x + 24.f, licensePos.y + 50.f},
                      localizedString(lang, _licenseStatusKey), 12, pillBg, pillFg);

    sf::Text lLine1(_font, uiTheme::utf8(_licenseLine1), 14);
    lLine1.setFillColor(colors.text);
    lLine1.setPosition({licensePos.x + 24.f, licensePos.y + 86.f});
    window.draw(lLine1);

    // Rental History Card
    uiTheme::drawShadowedCard(window, historyPos, {cardW, cardH}, 18.f, colors.card, colors.border, 1.f, colors.shadow);
    sf::Text hTitle(_font, localizedString(lang, "Rental history"), 16);
    hTitle.setStyle(sf::Text::Bold);
    hTitle.setFillColor(colors.text);
    hTitle.setPosition({historyPos.x + 24.f, historyPos.y + 20.f});
    window.draw(hTitle);

    sf::Text hLine1(_font, uiTheme::utf8(_historyLine1), 16);
    hLine1.setStyle(sf::Text::Bold);
    hLine1.setFillColor(colors.text);
    hLine1.setPosition({historyPos.x + 24.f, historyPos.y + 56.f});
    window.draw(hLine1);

    sf::Text hLine2(_font, uiTheme::utf8(_historyLine2), 14);
    hLine2.setFillColor(colors.muted);
    hLine2.setPosition({historyPos.x + 24.f, historyPos.y + 84.f});
    window.draw(hLine2);

    // Settings Card
    uiTheme::drawShadowedCard(window, settingsPos, {cardW, cardH}, 18.f, colors.card, colors.border, 1.f, colors.shadow);
    sf::Text sTitle(_font, localizedString(lang, "Settings"), 16);
    sTitle.setStyle(sf::Text::Bold);
    sTitle.setFillColor(colors.text);
    sTitle.setPosition({settingsPos.x + 24.f, settingsPos.y + 20.f});
    window.draw(sTitle);

    sf::Text sLine1(_font, uiTheme::utf8(_settingsLine1), 14);
    sLine1.setFillColor(colors.text);
    sLine1.setPosition({settingsPos.x + 24.f, settingsPos.y + 58.f});
    window.draw(sLine1);

    sf::Text sLine2(_font, uiTheme::utf8(_settingsLine2), 14);
    sLine2.setFillColor(colors.muted);
    sLine2.setPosition({settingsPos.x + 24.f, settingsPos.y + 84.f});
    window.draw(sLine2);

    drawButtons(window);
}
