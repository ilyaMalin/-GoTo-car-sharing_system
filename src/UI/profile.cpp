#include "profile.hpp"
#include "referenceSwitch.hpp"

profile::profile(referenceSwitch &referenceSwitch, const sf::Font &font)
    : display(referenceSwitch), _title(font, "My Profile", 58)
{
    _title.setPosition({80.f, 55.f});
    _title.setFillColor(_titleColor);

    addSection(font, "Personal information", "Name: Not specified\n"
                                             "Phone: Not specified\n"
                                             "Email: Not specified",
               {80.f, 140.f}, {640.f, 190.f});
    addSection(font, "Wallet", "Balance: 0.00 BYN", {80.f, 355.f}, {300.f, 190.f});
    addSection(font, "Driver license", "Not added", {420.f, 355.f}, {300.f, 190.f});
    addSection(font, "Rental history", "No completed trips yet", {80.f, 570.f}, {300.f, 190.f});
    addSection(font, "Settings", "Language: English\n"
                                 "Notifications: Enabled",
               {420.f, 570.f}, {300.f, 190.f});
    addButton(font, "Log out", 22, {80.f, 805.f}, {640.f, 58.f}, STATEWIN::SIGNIN);
}

void profile::setUser(const User *user)
{
    if (_sectionContents.size() < 5)
    {
        return;
    }

    if (!user)
    {
        _sectionContents[0].setString("Name: Not specified\n"
                                      "Phone: Not specified\n"
                                      "Email: Not specified");
        _sectionContents[1].setString("Balance: 0.00 BYN");
        _sectionContents[2].setString("Not added");
        _sectionContents[3].setString("No completed trips yet");
        _sectionContents[4].setString("Language: English\n"
                                      "Notifications: Enabled");
        return;
    }

    const std::string fullName = user->profile().fullName();
    const std::string nameStr = (fullName.empty() || fullName == " ") ? user->getLogin() : fullName;
    const std::string phoneStr = user->profile().phone().empty() ? "Not specified" : user->profile().phone();
    const std::string emailStr = user->profile().email().empty() ? "Not specified" : user->profile().email();

    _sectionContents[0].setString("Name: " + nameStr +
                                  "\nPhone: " + phoneStr +
                                  "\nEmail: " + emailStr);

    std::ostringstream balanceStream;
    balanceStream << "Balance: " << std::fixed << std::setprecision(2)
                  << user->wallet().balance() << " BYN";
    _sectionContents[1].setString(balanceStream.str());

    if (user->license().number().empty())
    {
        _sectionContents[2].setString("Not added");
    }
    else
    {
        _sectionContents[2].setString("No: " + user->license().number() +
                                      "\nCat: " + user->license().categories() +
                                      " (exp " + std::to_string(user->license().expiryYear()) + ")");
    }

    const auto count = user->history().records().size();
    if (count == 0)
    {
        _sectionContents[3].setString("No completed trips yet");
    }
    else
    {
        std::ostringstream histStream;
        histStream << "Trips: " << count
                   << "\nSpent: " << std::fixed << std::setprecision(2)
                   << user->history().totalSpent() << " BYN";
        _sectionContents[3].setString(histStream.str());
    }

    _sectionContents[4].setString("Language: " + user->settings().language +
                                  "\nNotifications: " +
                                  std::string(user->settings().notifications ? "Enabled" : "Disabled"));
}

void profile::addSection(const sf::Font &font, const std::string &title, const std::string &content, sf::Vector2f position, sf::Vector2f size)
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
    window.draw(_title);

    for (const auto &section : _sections)
    {
        window.draw(section);
    }

    for (const auto &title : _sectionTitles)
    {
        window.draw(title);
    }

    for (const auto &content : _sectionContents)
    {
        window.draw(content);
    }

    drawButtons(window);
}

void profile::update()
{
}

void profile::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    handleButtonsEvent(event, window);
}
