#include "walletScreen.hpp"

#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace
{
    sf::String utf8(const std::string &value)
    {
        return sf::String::fromUtf8(value.begin(), value.end());
    }

    std::string moneyString(double value)
    {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(2) << value << " BYN";
        return stream.str();
    }

    bool parseAmount(std::string value, double &amount)
    {
        value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char ch)
                                   { return std::isspace(ch) != 0; }),
                    value.end());
        std::replace(value.begin(), value.end(), ',', '.');
        if (value.empty())
            return false;

        std::size_t consumed = 0;
        try
        {
            amount = std::stod(value, &consumed);
        }
        catch (...)
        {
            return false;
        }
        return consumed == value.size() && std::isfinite(amount) && amount >= 0.01 && amount <= 10000.0;
    }
}

walletScreen::walletScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _title(font, "Wallet", 58),
      _subtitle(font, "Your balance, ready for the next ride", 23),
      _balanceCard({640.f, 300.f}, 26.f),
      _topUpCard({640.f, 480.f}, 26.f),
      _accentBar({7.f, 190.f}, 4.f),
      _decorCircleLarge(74.f),
      _decorCircleSmall(34.f),
      _balanceCaption(font, "AVAILABLE BALANCE", 17),
      _balanceValue(font, "0.00 BYN", 57),
      _balanceFootnote(font, "Ready to pay for your next trip", 18),
      _cardBrand(font, "GoTo  /  WALLET", 17),
      _topUpHeading(font, "Add funds", 30),
      _topUpDescription(font, "Choose an amount or enter your own", 18),
      _amountLabel(font, "Top-up amount", 19),
      _demoNotice(font, "Demo top-up: no real payment is processed.", 16),
      _amountChips{
          roundedRectangle({132.f, 58.f}, 16.f),
          roundedRectangle({132.f, 58.f}, 16.f),
          roundedRectangle({132.f, 58.f}, 16.f),
          roundedRectangle({132.f, 58.f}, 16.f)},
      _amountChipTexts{
          sf::Text(font, "+10 BYN", 18),
          sf::Text(font, "+25 BYN", 18),
          sf::Text(font, "+50 BYN", 18),
          sf::Text(font, "+100 BYN", 18)},
      _amountInput({576.f, 62.f}, {112.f, 765.f}, font),
      _screenLanguage(refSwitch.language())
{
    _title.setPosition({80.f, 54.f});
    _subtitle.setPosition({84.f, 127.f});

    _balanceCard.setPosition({80.f, 190.f});
    _accentBar.setPosition({112.f, 244.f});
    _balanceCaption.setPosition({142.f, 235.f});
    _balanceValue.setPosition({140.f, 278.f});
    _balanceFootnote.setPosition({144.f, 385.f});
    _cardBrand.setPosition({530.f, 222.f});
    _decorCircleLarge.setPosition({592.f, 300.f});
    _decorCircleSmall.setPosition({642.f, 250.f});

    _topUpCard.setPosition({80.f, 520.f});
    _topUpHeading.setPosition({112.f, 550.f});
    _topUpDescription.setPosition({112.f, 596.f});
    _amountLabel.setPosition({112.f, 727.f});
    _demoNotice.setPosition({112.f, 948.f});

    for (std::size_t i = 0; i < _amountChips.size(); ++i)
    {
        const float x = 112.f + static_cast<float>(i) * 144.f;
        _amountChips[i].setPosition({x, 650.f});
        const auto bounds = _amountChipTexts[i].getLocalBounds();
        _amountChipTexts[i].setPosition({x + (132.f - bounds.size.x) / 2.f - bounds.position.x,
                                         650.f + (58.f - bounds.size.y) / 2.f - bounds.position.y});
    }

    addButton(font, "Top up wallet", 22, {112.f, 865.f}, {576.f, 64.f}, STATEWIN::WALLET);
    addButton(font, "Back to profile", 22, {80.f, 1060.f}, {640.f, 60.f}, STATEWIN::PROFILE);

    _decorCircleLarge.setFillColor({255, 255, 255, 20});
    _decorCircleSmall.setFillColor({255, 255, 255, 28});
    _accentBar.setOutlineThickness(0.f);
    _amountInput.setFocus(false);
    applyLanguage();
    selectQuickAmount(1);
    refreshBalance();
}

void walletScreen::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Wallet"));
    _subtitle.setString(localizedString(language, "Your balance, ready for the next ride"));
    _balanceCaption.setString(localizedString(language, "AVAILABLE BALANCE"));
    _balanceFootnote.setString(localizedString(language, "Ready to pay for your next trip"));
    _cardBrand.setString("GoTo  /  WALLET");
    _topUpHeading.setString(localizedString(language, "Add funds"));
    _topUpDescription.setString(localizedString(language, "Choose an amount or enter your own"));
    _amountLabel.setString(localizedString(language, "Top-up amount"));
    _demoNotice.setString(localizedString(language, "Demo top-up: no real payment is processed."));

    const std::array<std::string, 4> amountLabels{
        "+10 BYN", "+25 BYN", "+50 BYN", "+100 BYN"};
    for (std::size_t i = 0; i < _amountChipTexts.size(); ++i)
    {
        _amountChipTexts[i].setString(amountLabels[i]);
        const auto bounds = _amountChipTexts[i].getLocalBounds();
        const float x = 112.f + static_cast<float>(i) * 144.f;
        _amountChipTexts[i].setPosition({x + (132.f - bounds.size.x) / 2.f - bounds.position.x,
                                         650.f + (58.f - bounds.size.y) / 2.f - bounds.position.y});
    }
    _screenLanguage = language;
}

void walletScreen::refreshBalance()
{
    const User *user = _referenceSwitch.currentUser();
    const double balance = user ? user->wallet().balance() : 0.0;
    _balanceValue.setString(utf8(moneyString(balance)));
}

void walletScreen::selectQuickAmount(std::size_t index)
{
    if (index >= _quickAmounts.size())
        return;

    _selectedAmount = static_cast<int>(index);
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << _quickAmounts[index];
    _amountInput.setText(stream.str());
    _amountInput.setFocus(false);
}

void walletScreen::topUp()
{
    User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _referenceSwitch.setStateWin(STATEWIN::SIGNIN);
        return;
    }

    double amount = 0.0;
    if (!parseAmount(_amountInput.getText(), amount))
    {
        _referenceSwitch.notify("Enter an amount from 0.01 to 10000.00 BYN.", NotifyType::Error);
        return;
    }

    amount = std::round(amount * 100.0) / 100.0;
    const double previousBalance = user->wallet().balance();
    if (!user->wallet().topUp(amount))
    {
        _referenceSwitch.notify("The amount could not be added.", NotifyType::Error);
        return;
    }

    if (!_referenceSwitch.saveCurrentUser())
    {
        user->wallet() = Wallet(previousBalance);
        _referenceSwitch.notify("Could not save wallet balance. Please try again.", NotifyType::Error);
        refreshBalance();
        return;
    }

    refreshBalance();
    _amountInput.setText("");
    _amountInput.setFocus(false);
    _selectedAmount = -1;

    _referenceSwitch.notify("Demo balance updated.", NotifyType::Success, 3.0f);
}

void walletScreen::onEnter()
{
    refreshBalance();
    _amountInput.setFocus(false);
}

void walletScreen::draw(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());

    auto balanceCard = _balanceCard;
    balanceCard.setFillColor(colors.card);
    balanceCard.setOutlineThickness(1.5f);
    balanceCard.setOutlineColor(colors.border);
    window.draw(balanceCard);

    auto topUpCard = _topUpCard;
    topUpCard.setFillColor(colors.card);
    topUpCard.setOutlineThickness(1.5f);
    topUpCard.setOutlineColor(colors.border);
    window.draw(topUpCard);

    auto accent = _accentBar;
    accent.setFillColor(colors.accent);
    window.draw(accent);

    auto title = _title;
    title.setFillColor(colors.text);
    window.draw(title);
    auto subtitle = _subtitle;
    subtitle.setFillColor(colors.muted);
    window.draw(subtitle);

    auto caption = _balanceCaption;
    caption.setFillColor(colors.muted);
    window.draw(caption);
    auto balance = _balanceValue;
    balance.setFillColor(colors.text);
    window.draw(balance);
    auto footnote = _balanceFootnote;
    footnote.setFillColor(colors.muted);
    window.draw(footnote);
    auto brand = _cardBrand;
    brand.setFillColor(colors.muted);
    window.draw(brand);

    auto largeCircle = _decorCircleLarge;
    largeCircle.setFillColor(colors.accentSoft);
    largeCircle.setPosition({565.f, 336.f});
    window.draw(largeCircle);
    auto smallCircle = _decorCircleSmall;
    smallCircle.setFillColor(colors.accent);
    smallCircle.setPosition({628.f, 265.f});
    window.draw(smallCircle);

    auto topUpHeading = _topUpHeading;
    topUpHeading.setFillColor(colors.text);
    window.draw(topUpHeading);
    auto topUpDescription = _topUpDescription;
    topUpDescription.setFillColor(colors.muted);
    window.draw(topUpDescription);
    auto amountLabel = _amountLabel;
    amountLabel.setFillColor(colors.text);
    window.draw(amountLabel);

    for (std::size_t i = 0; i < _amountChips.size(); ++i)
    {
        auto chip = _amountChips[i];
        const bool selected = static_cast<int>(i) == _selectedAmount;
        chip.setFillColor(selected ? colors.accent : colors.cardRaised);
        chip.setOutlineThickness(1.2f);
        chip.setOutlineColor(selected ? colors.accent : colors.border);
        window.draw(chip);

        auto label = _amountChipTexts[i];
        label.setFillColor(selected ? sf::Color::White : colors.text);
        window.draw(label);
    }

    _amountInput.draw(window);
    auto notice = _demoNotice;
    notice.setFillColor(colors.muted);
    window.draw(notice);

    drawButtons(window);
}

void walletScreen::update()
{
    syncLanguage();
    if (_screenLanguage != _referenceSwitch.language())
        applyLanguage();

    _amountInput.setTheme(_referenceSwitch.isDarkTheme());
    _amountInput.setColor();
    refreshBalance();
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

void walletScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleButtonsEvent(event, window))
        return;

    if (const auto *mouseMove = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f point = window.mapPixelToCoords(mouseMove->position);
        for (std::size_t i = 0; i < _amountChips.size(); ++i)
        {
            if (static_cast<int>(i) == _selectedAmount)
                continue;
            _amountChips[i].setFillColor(_amountChips[i].getGlobalBounds().contains(point)
                                             ? uiTheme::palette(_referenceSwitch.isDarkTheme()).accentSoft
                                             : uiTheme::palette(_referenceSwitch.isDarkTheme()).cardRaised);
        }
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f point = window.mapPixelToCoords(mouse->position);
            _amountInput.setFocus(_amountInput.getBoxBorder().contains(point));
            for (std::size_t i = 0; i < _amountChips.size(); ++i)
            {
                if (_amountChips[i].getGlobalBounds().contains(point))
                {
                    selectQuickAmount(i);
                    break;
                }
            }
        }
    }
    else if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape)
            _amountInput.setFocus(false);
    }

    _amountInput.handleEvent(event);
}
