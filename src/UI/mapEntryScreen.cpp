#include "mapEntryScreen.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Window/Mouse.hpp>

namespace
{
sf::FloatRect mapCardRect()
{
    return {{uiTheme::ContentLeft, 128.f}, {380.f, 452.f}};
}

sf::FloatRect addressCardRect()
{
    return {{uiTheme::ContentLeft + 400.f, 128.f}, {380.f, 452.f}};
}
} // namespace

mapEntryScreen::mapEntryScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font)
{
    addButton(font, "Open map", 16, {uiTheme::ContentLeft + 24.f, 508.f}, {332.f, 46.f},
              STATEWIN::INTERACTIVE_MAP, ButtonStyle::Primary);
    addButton(font, "Search address", 16, {uiTheme::ContentLeft + 424.f, 508.f}, {332.f, 46.f},
              STATEWIN::ADDRESS_SEARCH, ButtonStyle::Primary);
}

void mapEntryScreen::update()
{
    syncLanguage();
}

void mapEntryScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    if (handleButtonsEvent(event, window))
        return;

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            if (mapCardRect().contains(pos))
            {
                _referenceSwitch.setStateWin(STATEWIN::INTERACTIVE_MAP);
                return;
            }
            if (addressCardRect().contains(pos))
            {
                _referenceSwitch.setStateWin(STATEWIN::ADDRESS_SEARCH);
                return;
            }
        }
    }
}

void mapEntryScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();
    const sf::Vector2f mouse = uiTheme::mousePos(window);

    drawSidebar(window, _font, STATEWIN::MAP);
    drawHeader(window, _font, "Find a car", "Choose how you want to find available cars");

    // 1. Interactive Map Card
    const sf::FloatRect mc = mapCardRect();
    const bool mHover = mc.contains(mouse);
    uiTheme::drawShadowedCard(window, mc.position, mc.size, 20.f, colors.card,
                              mHover ? colors.accent : colors.border, mHover ? 1.8f : 1.f, colors.shadow);

    // Mini-map illustration
    const sf::Vector2f previewPos{mc.position.x + 24.f, mc.position.y + 24.f};
    const sf::Vector2f previewSize{mc.size.x - 48.f, 200.f};
    roundedRectangle miniMap(previewSize, 14.f);
    miniMap.setPosition(previewPos);
    miniMap.setFillColor(colors.cardRaised);
    miniMap.setOutlineThickness(1.f);
    miniMap.setOutlineColor(colors.border);
    window.draw(miniMap);

    // Decorative streets
    sf::RectangleShape r1({previewSize.x - 24.f, 6.f});
    r1.setPosition({previewPos.x + 12.f, previewPos.y + 62.f});
    r1.setFillColor(colors.border);
    window.draw(r1);

    sf::RectangleShape r2({previewSize.x - 24.f, 6.f});
    r2.setPosition({previewPos.x + 12.f, previewPos.y + 136.f});
    r2.setFillColor(colors.border);
    window.draw(r2);

    sf::RectangleShape r3({6.f, previewSize.y - 24.f});
    r3.setPosition({previewPos.x + 116.f, previewPos.y + 12.f});
    r3.setFillColor(colors.border);
    window.draw(r3);

    sf::RectangleShape r4({6.f, previewSize.y - 24.f});
    r4.setPosition({previewPos.x + 236.f, previewPos.y + 12.f});
    r4.setFillColor(colors.border);
    window.draw(r4);

    // Location pin
    sf::CircleShape halo(28.f);
    halo.setPosition({previewPos.x + 150.f, previewPos.y + 72.f});
    sf::Color hCol = colors.accent;
    hCol.a = 45;
    halo.setFillColor(hCol);
    window.draw(halo);

    sf::CircleShape pinOuter(14.f);
    pinOuter.setPosition({previewPos.x + 164.f, previewPos.y + 86.f});
    pinOuter.setFillColor(colors.accent);
    window.draw(pinOuter);

    sf::CircleShape pinInner(5.5f);
    pinInner.setPosition({previewPos.x + 172.5f, previewPos.y + 94.5f});
    pinInner.setFillColor(colors.accentText);
    window.draw(pinInner);

    uiTheme::drawPill(window, _font, {previewPos.x + 14.f, previewPos.y + 14.f},
                      localizedString(lang, "Map"), 12, colors.accentSoft, colors.accent);

    sf::Text mHead(_font, localizedString(lang, "Interactive map"), 20);
    mHead.setStyle(sf::Text::Bold);
    mHead.setFillColor(colors.text);
    mHead.setPosition({mc.position.x + 24.f, mc.position.y + 244.f});
    window.draw(mHead);

    sf::Text mDesc(_font, localizedString(lang, "Pan, zoom and click nearby cars directly on the map"), 14);
    mDesc.setFillColor(colors.muted);
    mDesc.setPosition({mc.position.x + 24.f, mc.position.y + 278.f});
    window.draw(mDesc);

    // 2. Address Search Card
    const sf::FloatRect ac = addressCardRect();
    const bool aHover = ac.contains(mouse);
    uiTheme::drawShadowedCard(window, ac.position, ac.size, 20.f, colors.card,
                              aHover ? colors.accent : colors.border, aHover ? 1.8f : 1.f, colors.shadow);

    const sf::Vector2f aPreviewPos{ac.position.x + 24.f, ac.position.y + 24.f};
    roundedRectangle addrBg(previewSize, 14.f);
    addrBg.setPosition(aPreviewPos);
    addrBg.setFillColor(colors.cardRaised);
    addrBg.setOutlineThickness(1.f);
    addrBg.setOutlineColor(colors.border);
    window.draw(addrBg);

    // Radar rings illustration
    const sf::Vector2f radarCenter{aPreviewPos.x + previewSize.x * 0.5f, aPreviewPos.y + previewSize.y * 0.5f};
    for (int ring = 3; ring >= 1; --ring)
    {
        const float rad = static_cast<float>(ring) * 26.f;
        sf::CircleShape circle(rad);
        circle.setPosition({radarCenter.x - rad, radarCenter.y - rad});
        circle.setFillColor(sf::Color::Transparent);
        circle.setOutlineThickness(1.5f);
        sf::Color rc = colors.accent;
        rc.a = static_cast<std::uint8_t>(110 - ring * 25);
        circle.setOutlineColor(rc);
        window.draw(circle);
    }

    sf::CircleShape centerDot(8.f);
    centerDot.setPosition({radarCenter.x - 8.f, radarCenter.y - 8.f});
    centerDot.setFillColor(colors.accent);
    window.draw(centerDot);

    uiTheme::drawPill(window, _font, {aPreviewPos.x + 14.f, aPreviewPos.y + 14.f},
                      localizedString(lang, "200 m radius"), 12, colors.successSoft, colors.success);

    sf::Text aHead(_font, localizedString(lang, "Search by address"), 20);
    aHead.setStyle(sf::Text::Bold);
    aHead.setFillColor(colors.text);
    aHead.setPosition({ac.position.x + 24.f, ac.position.y + 244.f});
    window.draw(aHead);

    sf::Text aDesc(_font, localizedString(lang, "Type a street or landmark to find cars within 200 m"), 14);
    aDesc.setFillColor(colors.muted);
    aDesc.setPosition({ac.position.x + 24.f, ac.position.y + 278.f});
    window.draw(aDesc);

    drawButtons(window);
}
