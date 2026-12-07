#include "rentalHistoryScreen.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"
#include "user/User.hpp"

#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace
{
std::string formatTimestamp(std::time_t timestamp)
{
    if (timestamp <= 0)
        return "-";
    const std::tm *local = std::localtime(&timestamp);
    if (!local)
        return "-";
    char buf[32]{};
    if (std::strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", local) == 0)
        return "-";
    return std::string(buf);
}

std::string formatMoney(double value)
{
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << value << " BYN";
    return ss.str();
}

sf::FloatRect prevButtonRect()
{
    return {{uiTheme::ContentLeft, 718.f}, {132.f, 40.f}};
}

sf::FloatRect nextButtonRect()
{
    return {{uiTheme::ContentLeft + uiTheme::ContentWidth - 132.f, 718.f}, {132.f, 40.f}};
}
} // namespace

rentalHistoryScreen::rentalHistoryScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _font(font)
{
    refreshFromUser();
}

void rentalHistoryScreen::onEnter()
{
    _page = 0;
    refreshFromUser();
}

void rentalHistoryScreen::refreshFromUser()
{
    const User *user = _referenceSwitch.currentUser();
    if (!user)
    {
        _records.clear();
        _totalTrips = 0;
        _totalSpent = 0.0;
        _hasActive = false;
        return;
    }

    _records = user->history().records();
    std::reverse(_records.begin(), _records.end());
    _totalTrips = static_cast<int>(_records.size());
    _totalSpent = user->history().totalSpent();
    _hasActive = user->history().hasActive();

    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    if (_page >= pageCount)
        _page = pageCount - 1;
}

void rentalHistoryScreen::changePage(int delta)
{
    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    if (delta < 0 && _page > 0)
        --_page;
    else if (delta > 0 && _page + 1 < pageCount)
        ++_page;
}

void rentalHistoryScreen::update()
{
    syncLanguage();
    refreshFromUser();
}

void rentalHistoryScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleSidebarEvent(event, window))
        return;

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            const sf::Vector2f pos = window.mapPixelToCoords(mouse->position);
            if (prevButtonRect().contains(pos))
            {
                changePage(-1);
                return;
            }
            if (nextButtonRect().contains(pos))
            {
                changePage(1);
                return;
            }
        }
    }

    handleButtonsEvent(event, window);
}

void rentalHistoryScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);
    const std::string &lang = _referenceSwitch.language();

    drawSidebar(window, _font, STATEWIN::RENTAL_HISTORY);
    drawHeader(window, _font, "Rental history", "Overview of your trips and charges");

    // 1. 3 KPI Cards
    const float statW = 246.f;
    const float statGap = 21.f;
    auto drawStat = [&](std::size_t idx, const std::string &lblKey, const sf::String &val, sf::Color accent)
    {
        const sf::Vector2f pos{uiTheme::ContentLeft + static_cast<float>(idx) * (statW + statGap), 108.f};
        uiTheme::drawShadowedCard(window, pos, {statW, 96.f}, 16.f, colors.card, colors.border, 1.f, colors.shadow);

        sf::Text lbl(_font, localizedString(lang, lblKey), 13);
        lbl.setFillColor(colors.muted);
        lbl.setPosition({pos.x + 20.f, pos.y + 18.f});
        window.draw(lbl);

        sf::Text v(_font, val, 24);
        v.setStyle(sf::Text::Bold);
        v.setFillColor(accent);
        v.setPosition({pos.x + 20.f, pos.y + 46.f});
        window.draw(v);
    };

    drawStat(0, "Total trips", std::to_string(_totalTrips), colors.text);
    drawStat(1, "Total spent", uiTheme::utf8(formatMoney(_totalSpent)), colors.accent);
    drawStat(2, "Active rental", localizedString(lang, _hasActive ? "Yes" : "No"),
             _hasActive ? colors.success : colors.muted);

    // 2. Trips List
    sf::Text listHeading(_font, localizedString(lang, "Trips"), 18);
    listHeading.setStyle(sf::Text::Bold);
    listHeading.setFillColor(colors.text);
    listHeading.setPosition({uiTheme::ContentLeft, 224.f});
    window.draw(listHeading);

    if (_records.empty())
    {
        const sf::Vector2f emptyPos{uiTheme::ContentLeft, 260.f};
        uiTheme::drawShadowedCard(window, emptyPos, {uiTheme::ContentWidth, 220.f}, 18.f,
                                  colors.card, colors.border, 1.f, colors.shadow);

        sf::Text eTitle(_font, localizedString(lang, "No rentals yet"), 20);
        eTitle.setStyle(sf::Text::Bold);
        eTitle.setFillColor(colors.text);
        eTitle.setPosition({emptyPos.x + 32.f, emptyPos.y + 68.f});
        window.draw(eTitle);

        sf::Text eDesc(_font, localizedString(lang, "Your completed and active rentals will appear here."), 14);
        eDesc.setFillColor(colors.muted);
        eDesc.setPosition({emptyPos.x + 32.f, emptyPos.y + 104.f});
        window.draw(eDesc);
        return;
    }

    const std::size_t startIdx = _page * RowsPerPage;
    for (std::size_t i = 0; i < RowsPerPage; ++i)
    {
        const std::size_t idx = startIdx + i;
        if (idx >= _records.size())
            break;

        const RentalRecord &rec = _records[idx];
        const bool isActive = rec.active();
        const sf::Vector2f rowPos{uiTheme::ContentLeft, 260.f + static_cast<float>(i) * 108.f};
        const sf::Vector2f rowSize{uiTheme::ContentWidth, 94.f};

        uiTheme::drawShadowedCard(window, rowPos, rowSize, 16.f, colors.card,
                                  isActive ? colors.success : colors.border, isActive ? 1.5f : 1.f, colors.shadow);

        const std::string vehicleTitle = localizedText(lang, "Vehicle #") + std::to_string(rec.vehicleId);
        sf::Text vTxt(_font, uiTheme::utf8(vehicleTitle), 17);
        vTxt.setStyle(sf::Text::Bold);
        vTxt.setFillColor(colors.text);
        vTxt.setPosition({rowPos.x + 22.f, rowPos.y + 18.f});
        window.draw(vTxt);

        const std::string datesStr = isActive
                                         ? (localizedText(lang, "Started: ") + formatTimestamp(rec.start))
                                         : (formatTimestamp(rec.start) + "  ->  " + formatTimestamp(rec.end));
        sf::Text dTxt(_font, uiTheme::utf8(datesStr), 13);
        dTxt.setFillColor(colors.muted);
        dTxt.setPosition({rowPos.x + 22.f, rowPos.y + 48.f});
        window.draw(dTxt);

        const sf::Color pillBg = isActive ? colors.successSoft : colors.cardRaised;
        const sf::Color pillFg = isActive ? colors.success : colors.muted;
        uiTheme::drawPill(window, _font, {rowPos.x + rowSize.x - 140.f, rowPos.y + 18.f},
                          localizedString(lang, isActive ? "Active" : "Completed"), 12, pillBg, pillFg);

        const std::string costStr = isActive ? localizedText(lang, "In progress") : formatMoney(rec.cost);
        sf::Text cTxt(_font, uiTheme::utf8(costStr), 16);
        cTxt.setStyle(sf::Text::Bold);
        cTxt.setFillColor(isActive ? colors.success : colors.text);
        const sf::FloatRect cb = cTxt.getLocalBounds();
        cTxt.setPosition({rowPos.x + rowSize.x - cb.size.x - 24.f, rowPos.y + 52.f});
        window.draw(cTxt);
    }

    // 3. Pagination
    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    if (pageCount > 1)
    {
        auto drawPageBtn = [&](sf::FloatRect rect, const std::string &key, bool enabled)
        {
            const bool hovered = enabled && uiTheme::isHovered(window, rect);
            roundedRectangle btn(rect.size, 10.f);
            btn.setPosition(rect.position);
            btn.setFillColor(hovered ? colors.accentSoft : colors.card);
            btn.setOutlineThickness(1.f);
            btn.setOutlineColor(hovered ? colors.accent : colors.border);
            window.draw(btn);

            sf::Text txt(_font, localizedString(lang, key), 14);
            txt.setFillColor(enabled ? (hovered ? colors.accent : colors.text) : colors.subtle);
            uiTheme::centerTextInRect(txt, rect);
            window.draw(txt);
        };

        drawPageBtn(prevButtonRect(), "Previous", _page > 0);
        drawPageBtn(nextButtonRect(), "Next", _page + 1 < pageCount);

        const std::string pageStr = std::to_string(_page + 1) + " / " + std::to_string(pageCount);
        sf::Text pTxt(_font, pageStr, 14);
        pTxt.setFillColor(colors.muted);
        uiTheme::centerTextInRect(pTxt, {{uiTheme::ContentLeft, 718.f}, {uiTheme::ContentWidth, 40.f}});
        window.draw(pTxt);
    }
}
