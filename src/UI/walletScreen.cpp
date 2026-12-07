#include "walletScreen.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace
{
sf::FloatRect chipRect(std::size_t index)
{
    const float w = 172.f;
    const float gap = 14.f;
    const float x = uiTheme::ContentLeft + 24.f + static_cast<float>(index) * (w + gap);
    return {{x, 404.f}, {w, 46.f}};
}

bool parseAmount(const std::string &raw, double &outAmount)
{
    std::string normalized;
    normalized.reserve(raw.size());
    for (char ch : raw)
    {
        if (ch == ' ' || ch == '\t')
            continue;
        normalized.push_back(ch == ',' ? '.' : ch);
    }
    if (normalized.empty())
        return false;

    try
    {
        std::size_t parsed = 0;
        const double value = std::stod(normalized, &parsed);
        if (parsed != normalized.size() || !std::isfinite(value) || value <= 0.0 || value > 100000.0)
            return false;
        outAmount = std::round(value * 100.0) / 100.0;
        return outAmount > 0.0;
    }
    catch (...)
    {
        return false;
    }
}
} // namespace

walletScreen::walletScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font),
      _amountInput({732.f, 48.f}, {uiTheme::ContentLeft + 24.f, 494.f}, font)
{
    _amountInput.setPlaceholder("25.00");
    addButton(font, "Top up", 16, {uiTheme::ContentLeft + 24.f, 562.f}, {260.f, 48.f},
              STATEWIN::WALLET, ButtonStyle::Primary);
    refreshBalance();
}

void walletScreen::onEnter()
{
    refreshBalance();
    _selectedAmount = -1;
    _amountInput.setText("");
    _amountInput.setFocus(false);
}

void walletScreen::refreshBalance()
{
    const User *user = _referenceSwitch.currentUser();
    const double balance = user ? user->wallet().balance() : 0.0;
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << balance << " BYN";
    _balanceText = ss.str();
}

void walletScreen::selectQuickAmount(std::size_t index)
{
    if (index >= _quickAmounts.size())
        return;
    _selectedAmount = static_cast<int>(index);
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << _quickAmounts[index];
    _amountInput.setText(ss.str());
}

void walletScreen::topUp()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _referenceSwitch.notify("No authenticated user", NotifyType::Error);
        return;
    }

    double amount = 0.0;
    if (!parseAmount(_amountInput.getText(), amount))
    {
        _referenceSwitch.notify("Enter a positive amount up to 100000 BYN.", NotifyType::Error);
        return;
    }

    const double previousBalance = user->wallet().balance();
    if (!user->wallet().topUp(amount))
    {
        _referenceSwitch.notify("Enter a positive amount up to 100000 BYN.", NotifyType::Error);
        return;
    }

    if (!_referenceSwitch.saveCurrentUser())
    {
        user->wallet() = Wallet(previousBalance);
        _referenceSwitch.notify("Could not update wallet balance.", NotifyType::Error);
        return;
    }

    refreshBalance();
    _selectedAmount = -1;
    _amountInput.setText("");
    _referenceSwitch.notify("Wallet topped up successfully.", NotifyType::Success, 2.5f);
}

void walletScreen::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::WALLET)
    {
        topUp();
        return;
    }
    display::handleButtonAction(target);
}

void walletScreen::update()
{
    syncLanguage();
    const bool dark = _referenceSwitch.isDarkTheme();
    _amountInput.setTheme(dark);
    _amountInput.setLanguage(_referenceSwitch.language());
    refreshBalance();
}

void walletScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Enter && _amountInput.isFocused())
        {
            topUp();
            return;
        }
    }

    _amountInput.handleEvent(event, window);

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            for (std::size_t i = 0; i < _quickAmounts.size(); ++i)
            {
                if (chipRect(i).contains(pos))
                {
                    selectQuickAmount(i);
                    return;
                }
            }
        }
    }

    handleButtonsEvent(event, window);
}

void walletScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();

    drawSidebar(window, _font, STATEWIN::WALLET);
    drawHeader(window, _font, "Wallet", "Manage your GoTo ride balance");

    // 1. Virtual Card
    const sf::Vector2f cardPos{uiTheme::ContentLeft, 108.f};
    const sf::Vector2f cardSize{uiTheme::ContentWidth, 176.f};
    const sf::Color cardBg = dark ? sf::Color{24, 54, 112} : sf::Color{23, 37, 84};
    uiTheme::drawShadowedCard(window, cardPos, cardSize, 22.f, cardBg, cardBg, 0.f, colors.shadow);

    sf::CircleShape c1(92.f);
    c1.setPosition({cardPos.x + cardSize.x - 150.f, cardPos.y - 36.f});
    c1.setFillColor({255, 255, 255, 18});
    window.draw(c1);

    sf::CircleShape c2(58.f);
    c2.setPosition({cardPos.x + cardSize.x - 195.f, cardPos.y + 72.f});
    c2.setFillColor({59, 130, 246, 48});
    window.draw(c2);

    uiTheme::drawPill(window, _font, {cardPos.x + 28.f, cardPos.y + 24.f},
                      localizedString(lang, "GoTo Pay"), 12, {255, 255, 255, 32}, {255, 255, 255});

    sf::Text caption(_font, localizedString(lang, "Current balance"), 14);
    caption.setFillColor({203, 213, 225});
    caption.setPosition({cardPos.x + 28.f, cardPos.y + 68.f});
    window.draw(caption);

    sf::Text val(_font, uiTheme::utf8(_balanceText), 40);
    val.setStyle(sf::Text::Bold);
    val.setFillColor({255, 255, 255});
    val.setPosition({cardPos.x + 28.f, cardPos.y + 92.f});
    window.draw(val);

    sf::Text foot(_font, localizedString(lang, "Available for trips"), 13);
    foot.setFillColor({148, 163, 184});
    foot.setPosition({cardPos.x + 28.f, cardPos.y + 142.f});
    window.draw(foot);

    // 2. Top Up Card
    const sf::Vector2f topPos{uiTheme::ContentLeft, 304.f};
    const sf::Vector2f topSize{uiTheme::ContentWidth, 374.f};
    uiTheme::drawShadowedCard(window, topPos, topSize, 20.f, colors.card, colors.border, 1.f, colors.shadow);

    sf::Text topHeading(_font, localizedString(lang, "Top up"), 19);
    topHeading.setStyle(sf::Text::Bold);
    topHeading.setFillColor(colors.text);
    topHeading.setPosition({topPos.x + 24.f, topPos.y + 22.f});
    window.draw(topHeading);

    sf::Text topDesc(_font, localizedString(lang, "Select a quick amount or enter your own"), 14);
    topDesc.setFillColor(colors.muted);
    topDesc.setPosition({topPos.x + 24.f, topPos.y + 52.f});
    window.draw(topDesc);

    const sf::Vector2f mouse = uiTheme::mousePos(window);
    for (std::size_t i = 0; i < _quickAmounts.size(); ++i)
    {
        const sf::FloatRect r = chipRect(i);
        const bool selected = (_selectedAmount == static_cast<int>(i));
        const bool hovered = r.contains(mouse);

        roundedRectangle chip(r.size, 12.f);
        chip.setPosition(r.position);
        chip.setFillColor(selected ? colors.accentSoft : (hovered ? colors.cardRaised : colors.inputBg));
        chip.setOutlineThickness(selected ? 1.8f : 1.f);
        chip.setOutlineColor(selected ? colors.accent : (hovered ? colors.borderFocus : colors.border));
        window.draw(chip);

        std::ostringstream amt;
        amt << "+" << static_cast<int>(_quickAmounts[i]) << " BYN";
        sf::Text txt(_font, amt.str(), 15);
        txt.setStyle(sf::Text::Bold);
        txt.setFillColor(selected ? colors.accent : colors.text);
        uiTheme::centerTextInRect(txt, r);
        window.draw(txt);
    }

    sf::Text amtLbl(_font, localizedString(lang, "Amount (BYN)"), 14);
    amtLbl.setFillColor(colors.text);
    amtLbl.setPosition({topPos.x + 24.f, 466.f});
    window.draw(amtLbl);

    _amountInput.draw(window);

    sf::Text demo(_font, localizedString(lang, "Demo mode: balance updates locally in SQLite"), 13);
    demo.setFillColor(colors.muted);
    demo.setPosition({topPos.x + 24.f, 634.f});
    window.draw(demo);

    drawButtons(window);
}
