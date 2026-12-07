#include "settings.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"
#include "user/UserValidator.hpp"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

namespace
{
sf::FloatRect languageRuRect()
{
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 156.f, 174.f}, {62.f, 34.f}};
}

sf::FloatRect languageEnRect()
{
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 86.f, 174.f}, {62.f, 34.f}};
}

sf::FloatRect notificationsTrackRect()
{
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 80.f, 246.f}, {56.f, 30.f}};
}

sf::FloatRect themeTrackRect()
{
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 80.f, 316.f}, {56.f, 30.f}};
}
} // namespace

settings::settings(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font)
{
    const float fieldX = uiTheme::ContentLeft + 24.f;
    const float fieldW = 354.f;
    _phoneInput = std::make_unique<inputBox>(sf::Vector2f{fieldW, 46.f}, sf::Vector2f{fieldX, 536.f}, font);
    _emailInput = std::make_unique<inputBox>(sf::Vector2f{fieldW, 46.f}, sf::Vector2f{fieldX + fieldW + 24.f, 536.f}, font);
    _phoneInput->setPlaceholder("+375291234567");
    _emailInput->setPlaceholder("name@example.com");

    addButton(font, "Save contacts", 15, {fieldX, 610.f}, {220.f, 44.f}, STATEWIN::SETTINGS, ButtonStyle::Primary);
}

void settings::refreshFromUser()
{
    const User *user = _referenceSwitch.currentUser();
    const std::string &lang = _referenceSwitch.language();
    _settingsLanguage = lang;

    if (!user)
    {
        _notificationsOn = true;
        _darkThemeOn = false;
        _accountLogin.clear();
        _accountId = 0;
        return;
    }

    _notificationsOn = user->settings().notifications;
    _darkThemeOn = user->settings().darkTheme;
    _accountLogin = user->getLogin();
    _accountId = user->getId();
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
    return false;
}

void settings::saveContactDetails()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _referenceSwitch.notify("No authenticated user", NotifyType::Error);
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
        _referenceSwitch.notify("Could not update contact details.", NotifyType::Error);
        return;
    }

    if (!_referenceSwitch.saveCurrentUser())
    {
        user->profile().setPhone(oldPhone);
        user->profile().setEmail(oldEmail);
        _referenceSwitch.notify("Could not save settings. Please try again.", NotifyType::Error);
        return;
    }

    _referenceSwitch.notify("Contact details saved.", NotifyType::Success, 2.5f);
}

void settings::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::SETTINGS)
    {
        saveContactDetails();
        return;
    }
    display::handleButtonAction(target);
}

void settings::update()
{
    syncLanguage();
    const bool dark = _referenceSwitch.isDarkTheme();
    const std::string &lang = _referenceSwitch.language();
    _phoneInput->setTheme(dark);
    _emailInput->setTheme(dark);
    _phoneInput->setLanguage(lang);
    _emailInput->setLanguage(lang);
    loadContactFields();
    refreshFromUser();
}

void settings::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Enter &&
            (_phoneInput->isFocused() || _emailInput->isFocused()))
        {
            saveContactDetails();
            return;
        }
        if (key->code == sf::Keyboard::Key::Tab)
        {
            if (_phoneInput->isFocused())
            {
                _phoneInput->setFocus(false);
                _emailInput->setFocus(true);
                return;
            }
            if (_emailInput->isFocused())
            {
                _emailInput->setFocus(false);
                _phoneInput->setFocus(true);
                return;
            }
        }
    }

    _phoneInput->handleEvent(event, window);
    _emailInput->handleEvent(event, window);

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            User *user = _referenceSwitch.currentUser();

            if (languageRuRect().contains(pos) && user && user->settings().language != "ru")
            {
                const std::string prev = user->settings().language;
                user->settings().language = "ru";
                if (!persistSettings())
                    user->settings().language = prev;
                return;
            }

            if (languageEnRect().contains(pos) && user && user->settings().language != "en")
            {
                const std::string prev = user->settings().language;
                user->settings().language = "en";
                if (!persistSettings())
                    user->settings().language = prev;
                return;
            }

            if (notificationsTrackRect().contains(pos) && user)
            {
                const bool prev = user->settings().notifications;
                user->settings().notifications = !prev;
                if (!persistSettings())
                    user->settings().notifications = prev;
                return;
            }

            if (themeTrackRect().contains(pos) && user)
            {
                const bool prev = user->settings().darkTheme;
                user->settings().darkTheme = !prev;
                if (!persistSettings())
                    user->settings().darkTheme = prev;
                return;
            }
        }
    }

    handleButtonsEvent(event, window);
}

void settings::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();

    drawSidebar(window, _font, STATEWIN::SETTINGS);
    drawHeader(window, _font, "Settings", "Customize your app experience");

    // 1. Preferences Card
    const sf::Vector2f prefPos{uiTheme::ContentLeft, 108.f};
    const sf::Vector2f prefSize{uiTheme::ContentWidth, 260.f};
    uiTheme::drawShadowedCard(window, prefPos, prefSize, 18.f, colors.card, colors.border, 1.f, colors.shadow);

    sf::Text prefHeading(_font, localizedString(lang, "Preferences"), 17);
    prefHeading.setStyle(sf::Text::Bold);
    prefHeading.setFillColor(colors.text);
    prefHeading.setPosition({prefPos.x + 24.f, prefPos.y + 20.f});
    window.draw(prefHeading);

    auto drawRow = [&](float y, const std::string &titleKey, const std::string &descKey, bool withDivider)
    {
        sf::Text t(_font, localizedString(lang, titleKey), 15);
        t.setStyle(sf::Text::Bold);
        t.setFillColor(colors.text);
        t.setPosition({prefPos.x + 24.f, y});
        window.draw(t);

        sf::Text d(_font, localizedString(lang, descKey), 13);
        d.setFillColor(colors.muted);
        d.setPosition({prefPos.x + 24.f, y + 22.f});
        window.draw(d);

        if (withDivider)
        {
            sf::RectangleShape div({prefSize.x - 48.f, 1.f});
            div.setPosition({prefPos.x + 24.f, y + 52.f});
            div.setFillColor(colors.border);
            window.draw(div);
        }
    };

    drawRow(166.f, "Language", "Choose interface language", true);
    drawRow(236.f, "Notifications", "Receive rental status updates", true);
    drawRow(306.f, "Dark theme", "Switch between light and dark appearance", false);

    // Language Segmented Control (RU / EN)
    auto drawLangBtn = [&](sf::FloatRect rect, const char *label, bool active)
    {
        roundedRectangle btn(rect.size, 10.f);
        btn.setPosition(rect.position);
        btn.setFillColor(active ? colors.accent : colors.cardRaised);
        btn.setOutlineThickness(1.f);
        btn.setOutlineColor(active ? colors.accent : colors.border);
        window.draw(btn);

        sf::Text txt(_font, label, 13);
        txt.setStyle(sf::Text::Bold);
        txt.setFillColor(active ? colors.accentText : colors.muted);
        uiTheme::centerTextInRect(txt, rect);
        window.draw(txt);
    };
    drawLangBtn(languageRuRect(), "RU", lang == "ru");
    drawLangBtn(languageEnRect(), "EN", lang != "ru");

    // Toggle switches
    auto drawToggle = [&](sf::FloatRect rect, bool on)
    {
        roundedRectangle track(rect.size, rect.size.y * 0.5f);
        track.setPosition(rect.position);
        track.setFillColor(on ? colors.accent : colors.border);
        window.draw(track);

        sf::CircleShape knob(11.f);
        knob.setPosition({
            on ? rect.position.x + rect.size.x - 26.f : rect.position.x + 4.f,
            rect.position.y + 4.f
        });
        knob.setFillColor(colors.accentText);
        window.draw(knob);
    };
    drawToggle(notificationsTrackRect(), _notificationsOn);
    drawToggle(themeTrackRect(), _darkThemeOn);

    // 2. Account & Contacts Card
    const sf::Vector2f accPos{uiTheme::ContentLeft, 388.f};
    const sf::Vector2f accSize{uiTheme::ContentWidth, 292.f};
    uiTheme::drawShadowedCard(window, accPos, accSize, 18.f, colors.card, colors.border, 1.f, colors.shadow);

    sf::Text accHeading(_font, localizedString(lang, "Account"), 17);
    accHeading.setStyle(sf::Text::Bold);
    accHeading.setFillColor(colors.text);
    accHeading.setPosition({accPos.x + 24.f, accPos.y + 20.f});
    window.draw(accHeading);

    const std::string loginStr = localizedText(lang, "Login: ") + (_accountLogin.empty() ? "-" : _accountLogin);
    const std::string idStr = localizedText(lang, "Account ID: ") + std::to_string(_accountId);
    const float w1 = uiTheme::drawPill(window, _font, {accPos.x + 24.f, accPos.y + 56.f},
                                       uiTheme::utf8(loginStr), 13, colors.accentSoft, colors.accent);
    uiTheme::drawPill(window, _font, {accPos.x + 36.f + w1, accPos.y + 56.f},
                      uiTheme::utf8(idStr), 13, colors.cardRaised, colors.muted);

    sf::Text phoneLbl(_font, localizedString(lang, "Phone number"), 13);
    phoneLbl.setFillColor(colors.muted);
    phoneLbl.setPosition({accPos.x + 24.f, 512.f});
    window.draw(phoneLbl);

    sf::Text emailLbl(_font, localizedString(lang, "Email"), 13);
    emailLbl.setFillColor(colors.muted);
    emailLbl.setPosition({accPos.x + 402.f, 512.f});
    window.draw(emailLbl);

    _phoneInput->draw(window);
    _emailInput->draw(window);

    drawButtons(window);
}
