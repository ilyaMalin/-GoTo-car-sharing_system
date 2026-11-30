#include "profile.hpp"
#include "referenceSwitch.hpp"
#include "Localization.hpp"

#include <iomanip>
#include <sstream>

namespace
{
    std::string translated(const std::string &language, const std::string &text)
    {
        return localizedText(language, text);
    }
    sf::String asSfString(const std::string &text)
    {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}

profile::profile(referenceSwitch &referenceSwitch, const sf::Font &font)
    : display(referenceSwitch), _title(font, "My Profile", 58)
{
    _title.setPosition({80.f, 55.f});
    _title.setFillColor(_titleColor);

    addSection(font, "Personal information", "", {80.f, 140.f}, {640.f, 190.f});
    addSection(font, "Wallet", "", {80.f, 355.f}, {300.f, 190.f});
    addSection(font, "Driver license", "", {420.f, 355.f}, {300.f, 190.f});
    addSection(font, "Rental history", "", {80.f, 570.f}, {300.f, 190.f});
    addSection(font, "Settings", "", {420.f, 570.f}, {300.f, 190.f});

    addButton(font, "Open Settings", 18, {445.f, 705.f}, {250.f, 38.f}, STATEWIN::SETTINGS);
    addButton(font, "Log out", 22, {80.f, 805.f}, {640.f, 58.f}, STATEWIN::SIGNIN);
    setUser(nullptr);
}

void profile::setUser(const User *user)
{
    if (_sectionContents.size() < 5)
        return;

    const std::string language = _referenceSwitch.language();
    if (!user)
    {
        _sectionContents[0].setString(asSfString(
            translated(language, "Name: ") + translated(language, "Not specified") + "\n" +
            translated(language, "Phone: ") + translated(language, "Not specified") + "\n" +
            translated(language, "Email: ") + translated(language, "Not specified")));
        _sectionContents[1].setString(asSfString(translated(language, "Balance: ") + "0.00 BYN"));
        _sectionContents[2].setString(asSfString(translated(language, "Not added")));
        _sectionContents[3].setString(asSfString(translated(language, "No completed trips yet")));
        _sectionContents[4].setString(asSfString(translated(language, "Manage application preferences")));
        return;
    }

    const std::string fullName = user->profile().fullName();
    const std::string name = (fullName.empty() || fullName == " ") ? user->getLogin() : fullName;
    const std::string phone = user->profile().phone().empty()
                                  ? translated(language, "Not specified")
                                  : user->profile().phone();
    const std::string email = user->profile().email().empty()
                                  ? translated(language, "Not specified")
                                  : user->profile().email();

    _sectionContents[0].setString(asSfString(
        translated(language, "Name: ") + name + "\n" +
        translated(language, "Phone: ") + phone + "\n" +
        translated(language, "Email: ") + email));

    std::ostringstream balance;
    balance << translated(language, "Balance: ") << std::fixed << std::setprecision(2)
            << user->wallet().balance() << " BYN";
    _sectionContents[1].setString(asSfString(balance.str()));

    if (user->license().number().empty())
    {
        _sectionContents[2].setString(asSfString(translated(language, "Not added")));
    }
    else
    {
        _sectionContents[2].setString(asSfString(
            translated(language, "No: ") + user->license().number() + "\n" +
            translated(language, "Cat: ") + user->license().categories() +
            translated(language, " (exp ") + std::to_string(user->license().expiryYear()) + ")"));
    }

    const auto tripCount = user->history().records().size();
    if (tripCount == 0)
    {
        _sectionContents[3].setString(asSfString(translated(language, "No completed trips yet")));
    }
    else
    {
        std::ostringstream history;
        history << translated(language, "Trips: ") << tripCount
                << "\n"
                << translated(language, "Spent: ") << std::fixed << std::setprecision(2)
                << user->history().totalSpent() << " BYN";
        _sectionContents[3].setString(asSfString(history.str()));
    }

    _sectionContents[4].setString(asSfString(
        translated(language, "Language: ") + (user->settings().language == "ru" ? "RU" : "EN") +
        "\n" + translated(language, "Notifications: ") +
        translated(language, user->settings().notifications ? "On" : "Off")));
}

void profile::addSection(const sf::Font &font, const std::string &title, const std::string &content,
                         sf::Vector2f position, sf::Vector2f size)
{
    roundedRectangle section(size, 22.f);
    section.setPosition(position);
    section.setFillColor(_sectionColor);
    section.setOutlineThickness(1.5f);
    section.setOutlineColor(_cardOutline);
    _sections.push_back(section);

    sf::Text sectionTitle(font, title, 27);
    sectionTitle.setPosition({position.x + 22.f, position.y + 18.f});
    sectionTitle.setFillColor(_titleColor);
    _sectionTitles.push_back(sectionTitle);

    sf::Text sectionContent(font, content, 21);
    sectionContent.setPosition({position.x + 22.f, position.y + 76.f});
    sectionContent.setFillColor(_textColor);
    _sectionContents.push_back(sectionContent);
}

void profile::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const sf::Color cardColor = dark ? sf::Color{37, 47, 63} : _sectionColor;
    const sf::Color outlineColor = dark ? sf::Color{64, 78, 99} : _cardOutline;
    const sf::Color titleColor = dark ? sf::Color{235, 240, 248} : _titleColor;
    const sf::Color textColor = dark ? sf::Color{172, 184, 201} : _textColor;

    auto title = _title;
    title.setFillColor(titleColor);
    window.draw(title);

    for (const auto &section : _sections)
    {
        auto card = section;
        card.setFillColor(cardColor);
        card.setOutlineColor(outlineColor);
        window.draw(card);
    }
    for (const auto &sectionTitle : _sectionTitles)
    {
        auto text = sectionTitle;
        text.setFillColor(titleColor);
        window.draw(text);
    }
    for (const auto &sectionContent : _sectionContents)
    {
        auto text = sectionContent;
        text.setFillColor(textColor);
        window.draw(text);
    }
    drawButtons(window);
}

void profile::update()
{
    syncLanguage();
    const std::string language = _referenceSwitch.language();
    _title.setString(localizedString(language, "My Profile"));

    static const char *sectionKeys[] = {
        "Personal information", "Wallet", "Driver license", "Rental history", "Settings"};
    for (std::size_t i = 0; i < _sectionTitles.size(); ++i)
        _sectionTitles[i].setString(localizedString(language, sectionKeys[i]));
    if (_sectionTitles.size() > 2)
        _sectionTitles[2].setCharacterSize(language == "ru" ? 19u : 27u);

    setUser(_referenceSwitch.currentUser());
}

void profile::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    handleButtonsEvent(event, window);
}
