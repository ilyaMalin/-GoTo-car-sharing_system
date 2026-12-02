#include "profile.hpp"

#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace
{
    sf::String asSfString(const std::string &text)
    {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}

profile::profile(referenceSwitch &referenceSwitch, const sf::Font &font)
    : display(referenceSwitch),
      _title(font, "My Profile", 58),
      _findRideHeading(font, "Find your next ride", 29),
      _findRideDescription(font, "Explore nearby cars on the interactive map", 18),
      _findRideCard({640.f, 150.f}, 24.f),
      _findRideAccent({7.f, 92.f}, 4.f),
      _mapLineOne({190.f, 7.f}),
      _mapLineTwo({150.f, 7.f}),
      _mapLineThree({112.f, 7.f}),
      _mapPin(18.f),
      _mapPinCenter(6.f)
{
    _title.setPosition({80.f, 48.f});

    _findRideCard.setPosition({80.f, 350.f});
    _findRideAccent.setPosition({108.f, 379.f});
    _findRideHeading.setPosition({134.f, 376.f});
    _findRideDescription.setPosition({134.f, 424.f});
    _mapLineOne.setPosition({500.f, 385.f});
    _mapLineOne.setRotation(sf::degrees(22.f));
    _mapLineTwo.setPosition({525.f, 440.f});
    _mapLineTwo.setRotation(sf::degrees(-28.f));
    _mapLineThree.setPosition({585.f, 370.f});
    _mapLineThree.setRotation(sf::degrees(-48.f));
    _mapPin.setPosition({616.f, 411.f});
    _mapPinCenter.setPosition({628.f, 423.f});

    addSection(font, "Personal information", "", {80.f, 150.f}, {640.f, 180.f});
    addSection(font, "Wallet", "", {80.f, 530.f}, {300.f, 200.f});
    addSection(font, "Driver license", "", {420.f, 530.f}, {300.f, 200.f});
    addSection(font, "Rental history", "", {80.f, 760.f}, {300.f, 200.f});
    addSection(font, "Settings", "", {420.f, 760.f}, {300.f, 200.f});

    addButton(font, "Find a car", 20, {478.f, 394.f}, {212.f, 56.f}, STATEWIN::MAP);
    addButton(font, "Top up", 17, {100.f, 676.f}, {260.f, 40.f}, STATEWIN::WALLET);
    addButton(font, "Manage license", 16, {440.f, 676.f}, {260.f, 40.f}, STATEWIN::DRIVER_LICENSE);
    addButton(font, "View history", 17, {100.f, 906.f}, {260.f, 40.f}, STATEWIN::RENTAL_HISTORY);
    addButton(font, "Open Settings", 17, {440.f, 906.f}, {260.f, 40.f}, STATEWIN::SETTINGS);
    addButton(font, "Log out", 22, {80.f, 1035.f}, {640.f, 62.f}, STATEWIN::SIGNIN);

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
            localizedText(language, "Name: ") + localizedText(language, "Not specified") + "\n" +
            localizedText(language, "Phone: ") + localizedText(language, "Not specified") + "\n" +
            localizedText(language, "Email: ") + localizedText(language, "Not specified")));
        _sectionContents[1].setString(asSfString(localizedText(language, "Balance: ") + "0.00 BYN"));
        _sectionContents[2].setString(localizedString(language, "Not added"));
        _sectionContents[3].setString(asSfString(localizedText(language, "Trips: ") + "0"));
        _sectionContents[4].setString(asSfString(
            localizedText(language, "Language: ") + "RU\n" +
            localizedText(language, "Notifications: ") + localizedText(language, "On")));
        return;
    }

    const std::string fullName = user->profile().fullName();
    const std::string name = (fullName.empty() || fullName == " ") ? user->getLogin() : fullName;
    const std::string phone = user->profile().phone().empty()
                                  ? localizedText(language, "Not specified")
                                  : user->profile().phone();
    const std::string email = user->profile().email().empty()
                                  ? localizedText(language, "Not specified")
                                  : user->profile().email();

    _sectionContents[0].setString(asSfString(
        localizedText(language, "Name: ") + name + "\n" +
        localizedText(language, "Phone: ") + phone + "\n" +
        localizedText(language, "Email: ") + email));

    std::ostringstream balance;
    balance << localizedText(language, "Balance: ") << std::fixed << std::setprecision(2)
            << user->wallet().balance() << " BYN";
    _sectionContents[1].setString(asSfString(balance.str()));

    if (user->license().number().empty())
    {
        _sectionContents[2].setString(localizedString(language, "Not added"));
    }
    else
    {
        _sectionContents[2].setString(asSfString(
            localizedText(language, "Categories: ") + user->license().categories() + "\n" +
            localizedText(language, "Expires: ") + std::to_string(user->license().expiryYear())));
    }

    const auto &records = user->history().records();
    const auto completed = static_cast<std::size_t>(std::count_if(records.begin(), records.end(),
                                                                  [](const RentalRecord &record)
                                                                  { return !record.active(); }));
    std::ostringstream history;
    history << localizedText(language, "Completed trips: ") << completed
            << "\n"
            << localizedText(language, "Spent: ") << std::fixed << std::setprecision(2)
            << user->history().totalSpent() << " BYN";
    _sectionContents[3].setString(asSfString(history.str()));

    _sectionContents[4].setString(asSfString(
        localizedText(language, "Language: ") + (user->settings().language == "ru" ? "RU" : "EN") +
        "\n" + localizedText(language, "Notifications: ") +
        localizedText(language, user->settings().notifications ? "On" : "Off")));
}

void profile::addSection(const sf::Font &font, const std::string &title, const std::string &content,
                         sf::Vector2f position, sf::Vector2f size)
{
    roundedRectangle section(size, 22.f);
    section.setPosition(position);
    _sections.push_back(section);

    sf::Text sectionTitle(font, localizedString(_referenceSwitch.language(), title), 26);
    sectionTitle.setPosition({position.x + 22.f, position.y + 18.f});
    _sectionTitles.push_back(sectionTitle);

    sf::Text sectionContent(font, content, 19);
    sectionContent.setPosition({position.x + 22.f, position.y + 70.f});
    _sectionContents.push_back(sectionContent);
}

void profile::draw(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());

    auto title = _title;
    title.setFillColor(colors.text);
    window.draw(title);

    auto mapCard = _findRideCard;
    mapCard.setFillColor(colors.card);
    mapCard.setOutlineThickness(1.5f);
    mapCard.setOutlineColor(colors.border);
    window.draw(mapCard);

    auto mapAccent = _findRideAccent;
    mapAccent.setFillColor(colors.accent);
    window.draw(mapAccent);

    auto mapHeading = _findRideHeading;
    mapHeading.setFillColor(colors.text);
    window.draw(mapHeading);
    auto mapDescription = _findRideDescription;
    mapDescription.setFillColor(colors.muted);
    window.draw(mapDescription);

    const sf::Color roadColor = _referenceSwitch.isDarkTheme()
                                    ? sf::Color{82, 101, 127, 210}
                                    : sf::Color{191, 207, 224, 230};
    for (const sf::RectangleShape *road : {&_mapLineOne, &_mapLineTwo, &_mapLineThree})
    {
        auto line = *road;
        line.setFillColor(roadColor);
        window.draw(line);
    }
    auto pin = _mapPin;
    pin.setFillColor(colors.accent);
    window.draw(pin);
    auto pinCenter = _mapPinCenter;
    pinCenter.setFillColor(sf::Color::White);
    window.draw(pinCenter);

    for (const auto &section : _sections)
    {
        auto card = section;
        card.setFillColor(colors.card);
        card.setOutlineThickness(1.4f);
        card.setOutlineColor(colors.border);
        window.draw(card);
    }

    for (const auto &titleText : _sectionTitles)
    {
        auto text = titleText;
        text.setFillColor(colors.text);
        window.draw(text);
    }
    for (const auto &content : _sectionContents)
    {
        auto text = content;
        text.setFillColor(colors.muted);
        window.draw(text);
    }

    drawButtons(window);
}

void profile::update()
{
    syncLanguage();
    const std::string language = _referenceSwitch.language();
    _title.setString(localizedString(language, "My Profile"));
    _findRideHeading.setString(localizedString(language, "Find your next ride"));
    _findRideDescription.setString(localizedString(language, "Explore nearby cars on the interactive map"));

    static const char *sectionKeys[] = {
        "Personal information", "Wallet", "Driver license", "Rental history", "Settings"};
    for (std::size_t i = 0; i < _sectionTitles.size(); ++i)
    {
        _sectionTitles[i].setString(localizedString(language, sectionKeys[i]));
        if (i == 2)
            _sectionTitles[i].setCharacterSize(language == "ru" ? 21u : 26u);
    }
    setUser(_referenceSwitch.currentUser());
}

void profile::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    handleButtonsEvent(event, window);
}
