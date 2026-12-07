#include "display.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Window/Mouse.hpp>
#include <array>
#include <cctype>
#include <iomanip>
#include <sstream>

namespace
{
struct NavEntry
{
    STATEWIN screen;
    const char *labelKey;
};

constexpr std::array<NavEntry, 8> SidebarNavItems{{
    {STATEWIN::PROFILE, "My Profile"},
    {STATEWIN::MAP, "Find a car"},
    {STATEWIN::INTERACTIVE_MAP, "Interactive map"},
    {STATEWIN::ADDRESS_SEARCH, "Search by address"},
    {STATEWIN::WALLET, "Wallet"},
    {STATEWIN::DRIVER_LICENSE, "Driver license"},
    {STATEWIN::RENTAL_HISTORY, "Rental history"},
    {STATEWIN::SETTINGS, "Settings"},
}};

sf::FloatRect navItemRect(std::size_t index)
{
    const float y = 172.f + static_cast<float>(index) * 50.f;
    return {{18.f, y}, {uiTheme::SidebarWidth - 36.f, 42.f}};
}

sf::FloatRect activeRentalBadgeRect()
{
    return {{18.f, 692.f}, {uiTheme::SidebarWidth - 36.f, 44.f}};
}

sf::FloatRect logoutRect()
{
    return {{18.f, 750.f}, {uiTheme::SidebarWidth - 36.f, 44.f}};
}
} // namespace

void display::syncLanguage()
{
    const std::string &language = _referenceSwitch.language();
    if (_activeLanguage == language)
        return;

    _activeLanguage = language;

    for (auto &ref : _references)
        ref.label.setString(localizedString(language, ref.key));

    for (auto &btn : _buttons)
    {
        btn.label.setString(localizedString(language, btn.key));
        uiTheme::centerTextInRect(btn.label, btn.shape.getGlobalBounds());
    }
}

void display::addReference(const sf::Font &font, const std::string &key, unsigned int charSize,
                           sf::Vector2f position, STATEWIN target)
{
    sf::Text text(font, localizedString(_referenceSwitch.language(), key), charSize);
    text.setPosition(position);
    _references.push_back({std::move(text), target, key});
}

void display::addButton(const sf::Font &font, const std::string &key, unsigned int charSize,
                        sf::Vector2f position, sf::Vector2f size, STATEWIN target, ButtonStyle style)
{
    roundedRectangle shape(size, 12.f);
    shape.setPosition(position);

    sf::Text label(font, localizedString(_referenceSwitch.language(), key), charSize);
    uiTheme::centerTextInRect(label, shape.getGlobalBounds());

    _buttons.push_back({std::move(shape), std::move(label), target, key, style});
}

void display::handleButtonAction(STATEWIN target)
{
    _referenceSwitch.setStateWin(target);
}

void display::drawReferences(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    const sf::Vector2f mouse = uiTheme::mousePos(window);

    for (const auto &ref : _references)
    {
        sf::Text item = ref.label;
        const bool hovered = item.getGlobalBounds().contains(mouse);
        item.setFillColor(hovered ? colors.accentHover : colors.accent);
        if (hovered)
            item.setStyle(sf::Text::Underlined);
        window.draw(item);
    }
}

bool display::handleReferencesEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            for (const auto &ref : _references)
            {
                if (ref.label.getGlobalBounds().contains(pos))
                {
                    _referenceSwitch.setStateWin(ref.target);
                    return true;
                }
            }
        }
    }
    return false;
}

void display::drawButtons(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    const sf::Vector2f mouse = uiTheme::mousePos(window);

    for (const auto &btn : _buttons)
    {
        roundedRectangle shape = btn.shape;
        sf::Text label = btn.label;
        const bool hovered = shape.getGlobalBounds().contains(mouse);

        switch (btn.style)
        {
        case ButtonStyle::Primary:
            shape.setFillColor(hovered ? colors.accentHover : colors.accent);
            label.setFillColor(colors.accentText);
            break;
        case ButtonStyle::Secondary:
            shape.setFillColor(hovered ? colors.accentSoft : colors.cardRaised);
            shape.setOutlineThickness(1.1f);
            shape.setOutlineColor(hovered ? colors.accent : colors.border);
            label.setFillColor(hovered ? colors.accent : colors.text);
            break;
        case ButtonStyle::Danger:
            shape.setFillColor(hovered ? colors.danger : colors.dangerSoft);
            shape.setOutlineThickness(1.1f);
            shape.setOutlineColor(colors.danger);
            label.setFillColor(hovered ? colors.accentText : colors.danger);
            break;
        case ButtonStyle::Ghost:
            shape.setFillColor(hovered ? colors.cardRaised : sf::Color::Transparent);
            label.setFillColor(hovered ? colors.text : colors.muted);
            break;
        }

        window.draw(shape);
        window.draw(label);
    }
}

bool display::handleButtonsEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            for (const auto &btn : _buttons)
            {
                if (btn.shape.getGlobalBounds().contains(pos))
                {
                    handleButtonAction(btn.target);
                    return true;
                }
            }
        }
    }
    return false;
}

void display::drawSidebar(sf::RenderWindow &window, const sf::Font &font, STATEWIN activeScreen) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();
    const sf::Vector2f mouse = uiTheme::mousePos(window);

    // Sidebar background
    sf::RectangleShape rail({uiTheme::SidebarWidth, uiTheme::ViewHeight});
    rail.setPosition({0.f, 0.f});
    rail.setFillColor(colors.sidebar);
    window.draw(rail);

    sf::RectangleShape divider({1.f, uiTheme::ViewHeight});
    divider.setPosition({uiTheme::SidebarWidth, 0.f});
    divider.setFillColor(colors.border);
    window.draw(divider);

    // Brand mark
    roundedRectangle logoBox({38.f, 38.f}, 11.f);
    logoBox.setPosition({20.f, 22.f});
    logoBox.setFillColor(colors.accent);
    window.draw(logoBox);

    sf::Text logoGlyph(font, "G", 21);
    logoGlyph.setStyle(sf::Text::Bold);
    logoGlyph.setFillColor(colors.accentText);
    uiTheme::centerTextInRect(logoGlyph, logoBox.getGlobalBounds());
    window.draw(logoGlyph);

    sf::Text brandName(font, "GoTo", 21);
    brandName.setStyle(sf::Text::Bold);
    brandName.setFillColor(colors.text);
    brandName.setPosition({68.f, 20.f});
    window.draw(brandName);

    sf::Text brandTag(font, localizedString(lang, "Car Sharing"), 12);
    brandTag.setFillColor(colors.muted);
    brandTag.setPosition({69.f, 44.f});
    window.draw(brandTag);

    // User mini-card
    const User *user = _referenceSwitch.currentUser();
    roundedRectangle userCard({uiTheme::SidebarWidth - 36.f, 62.f}, 14.f);
    userCard.setPosition({18.f, 82.f});
    userCard.setFillColor(colors.cardRaised);
    userCard.setOutlineThickness(1.f);
    userCard.setOutlineColor(colors.border);
    window.draw(userCard);

    sf::CircleShape avatar(18.f);
    avatar.setPosition({28.f, 95.f});
    avatar.setFillColor(colors.accentSoft);
    window.draw(avatar);

    std::string displayName = user ? user->profile().fullName() : "Guest";
    if (displayName.empty() || displayName == " ")
        displayName = user ? user->getLogin() : "Guest";
    std::string initial = "?";
    if (!displayName.empty())
        initial = std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(displayName[0]))));

    sf::Text avatarText(font, uiTheme::utf8(initial), 16);
    avatarText.setStyle(sf::Text::Bold);
    avatarText.setFillColor(colors.accent);
    uiTheme::centerTextInRect(avatarText, avatar.getGlobalBounds());
    window.draw(avatarText);

    if (displayName.size() > 15)
        displayName = displayName.substr(0, 14) + "...";

    sf::Text nameText(font, uiTheme::utf8(displayName), 14);
    nameText.setStyle(sf::Text::Bold);
    nameText.setFillColor(colors.text);
    nameText.setPosition({74.f, 94.f});
    window.draw(nameText);

    std::ostringstream bal;
    bal << std::fixed << std::setprecision(2) << (user ? user->wallet().balance() : 0.0) << " BYN";
    sf::Text balText(font, bal.str(), 12);
    balText.setFillColor(user && user->wallet().balance() > 0.0 ? colors.success : colors.muted);
    balText.setPosition({74.f, 115.f});
    window.draw(balText);

    // Navigation items
    for (std::size_t i = 0; i < SidebarNavItems.size(); ++i)
    {
        const sf::FloatRect rect = navItemRect(i);
        const bool isActive = (SidebarNavItems[i].screen == activeScreen);
        const bool hovered = rect.contains(mouse);

        if (isActive || hovered)
        {
            roundedRectangle bg(rect.size, 11.f);
            bg.setPosition(rect.position);
            bg.setFillColor(isActive ? colors.accentSoft : colors.cardRaised);
            window.draw(bg);
        }

        if (isActive)
        {
            roundedRectangle indicator({4.f, 22.f}, 2.f);
            indicator.setPosition({rect.position.x + 2.f, rect.position.y + 10.f});
            indicator.setFillColor(colors.accent);
            window.draw(indicator);
        }

        sf::Text navLabel(font, localizedString(lang, SidebarNavItems[i].labelKey), 15);
        if (isActive)
            navLabel.setStyle(sf::Text::Bold);
        navLabel.setFillColor(isActive ? colors.accent : (hovered ? colors.text : colors.muted));
        const sf::FloatRect lb = navLabel.getLocalBounds();
        navLabel.setPosition({
            rect.position.x + 16.f,
            rect.position.y + (rect.size.y - lb.size.y) * 0.5f - lb.position.y
        });
        window.draw(navLabel);
    }

    // Active rental badge
    if (user && user->history().hasActive())
    {
        const sf::FloatRect badge = activeRentalBadgeRect();
        const bool hovered = badge.contains(mouse);
        roundedRectangle bg(badge.size, 11.f);
        bg.setPosition(badge.position);
        bg.setFillColor(hovered ? colors.success : colors.successSoft);
        bg.setOutlineThickness(1.f);
        bg.setOutlineColor(colors.success);
        window.draw(bg);

        sf::CircleShape pulse(4.f);
        pulse.setPosition({badge.position.x + 14.f, badge.position.y + 18.f});
        pulse.setFillColor(hovered ? colors.accentText : colors.success);
        window.draw(pulse);

        sf::Text badgeText(font, localizedString(lang, "Active rental"), 14);
        badgeText.setStyle(sf::Text::Bold);
        badgeText.setFillColor(hovered ? colors.accentText : colors.success);
        const sf::FloatRect tb = badgeText.getLocalBounds();
        badgeText.setPosition({
            badge.position.x + 30.f,
            badge.position.y + (badge.size.y - tb.size.y) * 0.5f - tb.position.y
        });
        window.draw(badgeText);
    }

    // Log out button
    const sf::FloatRect outRect = logoutRect();
    const bool outHover = outRect.contains(mouse);
    roundedRectangle outBg(outRect.size, 11.f);
    outBg.setPosition(outRect.position);
    outBg.setFillColor(outHover ? colors.dangerSoft : colors.cardRaised);
    outBg.setOutlineThickness(1.f);
    outBg.setOutlineColor(outHover ? colors.danger : colors.border);
    window.draw(outBg);

    sf::Text outText(font, localizedString(lang, "Log out"), 15);
    outText.setFillColor(outHover ? colors.danger : colors.muted);
    uiTheme::centerTextInRect(outText, outRect);
    window.draw(outText);
}

bool display::handleSidebarEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>();
    if (!mouse || mouse->button != sf::Mouse::Button::Left)
        return false;

    const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
    if (pos.x > uiTheme::SidebarWidth)
        return false;

    for (std::size_t i = 0; i < SidebarNavItems.size(); ++i)
    {
        if (navItemRect(i).contains(pos))
        {
            _referenceSwitch.setStateWin(SidebarNavItems[i].screen);
            return true;
        }
    }

    const User *user = _referenceSwitch.currentUser();
    if (user && user->history().hasActive() && activeRentalBadgeRect().contains(pos))
    {
        _referenceSwitch.setStateWin(STATEWIN::INTERACTIVE_MAP);
        return true;
    }

    if (logoutRect().contains(pos))
    {
        _referenceSwitch.setStateWin(STATEWIN::SIGNIN);
        return true;
    }

    return true;
}

void display::drawHeader(sf::RenderWindow &window, const sf::Font &font,
                         const std::string &titleKey, const std::string &subtitleKey) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    const std::string &lang = _referenceSwitch.language();

    sf::Text title(font, localizedString(lang, titleKey), 28);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(colors.text);
    title.setPosition({uiTheme::ContentLeft, uiTheme::ContentTop});
    window.draw(title);

    if (!subtitleKey.empty())
    {
        sf::Text subtitle(font, localizedString(lang, subtitleKey), 14);
        subtitle.setFillColor(colors.muted);
        subtitle.setPosition({uiTheme::ContentLeft, uiTheme::ContentTop + 38.f});
        window.draw(subtitle);
    }
}
