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
    sf::String utf8(const std::string &value)
    {
        return sf::String::fromUtf8(value.begin(), value.end());
    }

    std::string formatMoney(double value)
    {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(2) << value << " BYN";
        return stream.str();
    }

    std::string formatDate(std::time_t timestamp)
    {
        if (timestamp <= 0)
            return "—";

        const std::tm *local = std::localtime(&timestamp);
        if (!local)
            return "—";

        std::ostringstream stream;
        stream << std::put_time(local, "%d.%m.%Y  %H:%M");
        return stream.str();
    }
}

rentalHistoryScreen::RentalRow::RentalRow(const sf::Font &font)
    : card({640.f, 104.f}, 18.f),
      statusPill({124.f, 30.f}, 14.f),
      vehicle(font, "Vehicle #0", 23),
      dates(font, "", 16),
      cost(font, "", 21),
      status(font, "", 14)
{
}

rentalHistoryScreen::rentalHistoryScreen(referenceSwitch &refSwitch, const sf::Font &font)
    : display(refSwitch),
      _title(font, "Rental history", 58),
      _subtitle(font, "Every trip, in one place", 23),
      _statsHeading(font, "Your activity", 26),
      _countLabel(font, "TOTAL TRIPS", 15),
      _countValue(font, "0", 34),
      _spentLabel(font, "TOTAL SPENT", 15),
      _spentValue(font, "0.00 BYN", 28),
      _activeLabel(font, "ACTIVE RENTAL", 15),
      _activeValue(font, "None", 24),
      _listHeading(font, "Recent trips", 26),
      _emptyTitle(font, "No trips yet", 26),
      _emptyDescription(font, "Your completed and active rentals will appear here.", 18),
      _pageLabel(font, "1 / 1", 17),
      _statCards{
          roundedRectangle({200.f, 142.f}, 20.f),
          roundedRectangle({200.f, 142.f}, 20.f),
          roundedRectangle({200.f, 142.f}, 20.f)},
      _emptyCard({640.f, 250.f}, 22.f),
      _previousButton({52.f, 42.f}, 14.f),
      _nextButton({52.f, 42.f}, 14.f),
      _previousText(font, "<", 23),
      _nextText(font, ">", 23),
      _rows{RentalRow(font), RentalRow(font), RentalRow(font), RentalRow(font)},
      _screenLanguage(refSwitch.language())
{
    _title.setPosition({80.f, 54.f});
    _subtitle.setPosition({84.f, 127.f});
    _statsHeading.setPosition({80.f, 185.f});

    const std::array<float, 3> statX{80.f, 300.f, 520.f};
    for (std::size_t i = 0; i < _statCards.size(); ++i)
        _statCards[i].setPosition({statX[i], 230.f});

    _countLabel.setPosition({104.f, 255.f});
    _countValue.setPosition({104.f, 292.f});
    _spentLabel.setPosition({324.f, 255.f});
    _spentValue.setPosition({324.f, 292.f});
    _activeLabel.setPosition({544.f, 255.f});
    _activeValue.setPosition({544.f, 292.f});

    _listHeading.setPosition({80.f, 405.f});
    _emptyCard.setPosition({80.f, 462.f});
    _emptyTitle.setPosition({112.f, 520.f});
    _emptyDescription.setPosition({112.f, 570.f});

    for (std::size_t i = 0; i < _rows.size(); ++i)
    {
        const float y = 462.f + static_cast<float>(i) * 116.f;
        auto &row = _rows[i];
        row.card.setPosition({80.f, y});
        row.statusPill.setPosition({568.f, y + 58.f});
        row.vehicle.setPosition({108.f, y + 16.f});
        row.dates.setPosition({108.f, y + 59.f});
        row.cost.setPosition({568.f, y + 18.f});
        row.status.setPosition({568.f, y + 63.f});
    }

    _previousButton.setPosition({518.f, 946.f});
    _nextButton.setPosition({648.f, 946.f});
    _previousText.setPosition({536.f, 951.f});
    _nextText.setPosition({666.f, 951.f});
    _pageLabel.setPosition({592.f, 956.f});

    addButton(font, "Back to profile", 22, {80.f, 1035.f}, {640.f, 60.f}, STATEWIN::PROFILE);
    applyLanguage();
}

void rentalHistoryScreen::applyLanguage()
{
    const std::string &language = _referenceSwitch.language();
    _title.setString(localizedString(language, "Rental history"));
    _subtitle.setString(localizedString(language, "Every trip, in one place"));
    _statsHeading.setString(localizedString(language, "Your activity"));
    _countLabel.setString(localizedString(language, "TOTAL TRIPS"));
    _spentLabel.setString(localizedString(language, "TOTAL SPENT"));
    _activeLabel.setString(localizedString(language, "ACTIVE RENTAL"));
    _listHeading.setString(localizedString(language, "Recent trips"));
    _emptyTitle.setString(localizedString(language, "No trips yet"));
    _emptyDescription.setString(localizedString(language, "Your completed and active rentals will appear here."));
    _screenLanguage = language;
    refreshFromUser();
}

void rentalHistoryScreen::refreshFromUser()
{
    const User *user = _referenceSwitch.currentUser();
    _records.clear();
    if (user)
    {
        const auto &records = user->history().records();
        _records.assign(records.rbegin(), records.rend());
        _countValue.setString(std::to_string(records.size()));
        _spentValue.setString(utf8(formatMoney(user->history().totalSpent())));
        _activeValue.setString(localizedString(_referenceSwitch.language(), user->history().hasActive() ? "Yes" : "No"));
    }
    else
    {
        _countValue.setString("0");
        _spentValue.setString("0.00 BYN");
        _activeValue.setString(localizedString(_referenceSwitch.language(), "No"));
    }

    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    if (_page >= pageCount)
        _page = pageCount - 1;
    refreshRows();
}

void rentalHistoryScreen::refreshRows()
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    _pageLabel.setString(std::to_string(_page + 1) + " / " + std::to_string(pageCount));

    for (std::size_t i = 0; i < _rows.size(); ++i)
    {
        const std::size_t recordIndex = _page * RowsPerPage + i;
        RentalRow &row = _rows[i];
        if (recordIndex >= _records.size())
        {
            row.vehicle.setString("");
            row.dates.setString("");
            row.cost.setString("");
            row.status.setString("");
            row.active = false;
            continue;
        }

        const RentalRecord &record = _records[recordIndex];
        row.active = record.active();
        row.vehicle.setString(utf8(localizedText(_referenceSwitch.language(), "Vehicle #") + std::to_string(record.vehicleId)));

        std::string dateLine = formatDate(record.start);
        if (record.active())
            dateLine += "   ·   " + localizedText(_referenceSwitch.language(), "In progress");
        else
            dateLine += "   —   " + formatDate(record.end);
        row.dates.setString(utf8(dateLine));
        row.cost.setString(record.active() ? "—" : utf8(formatMoney(record.cost)));
        row.status.setString(localizedString(_referenceSwitch.language(), record.active() ? "In progress" : "Completed"));
        const auto statusBounds = row.status.getLocalBounds();
        row.status.setPosition({568.f + (124.f - statusBounds.size.x) / 2.f - statusBounds.position.x,
                                row.card.getPosition().y + 63.f});
        row.statusPill.setFillColor(record.active() ? colors.success : colors.accentSoft);
        row.statusPill.setOutlineThickness(0.f);
    }
}

void rentalHistoryScreen::changePage(int delta)
{
    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    if (delta < 0 && _page > 0)
        --_page;
    else if (delta > 0 && _page + 1 < pageCount)
        ++_page;
    refreshRows();
}

void rentalHistoryScreen::onEnter()
{
    _page = 0;
    refreshFromUser();
}

void rentalHistoryScreen::draw(sf::RenderWindow &window) const
{
    const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());

    auto drawText = [&](const sf::Text &source, sf::Color color)
    {
        auto text = source;
        text.setFillColor(color);
        window.draw(text);
    };
    auto drawCard = [&](const roundedRectangle &source)
    {
        auto card = source;
        card.setFillColor(colors.card);
        card.setOutlineThickness(1.4f);
        card.setOutlineColor(colors.border);
        window.draw(card);
    };

    drawText(_title, colors.text);
    drawText(_subtitle, colors.muted);
    drawText(_statsHeading, colors.text);

    for (const auto &card : _statCards)
        drawCard(card);
    drawText(_countLabel, colors.muted);
    drawText(_countValue, colors.text);
    drawText(_spentLabel, colors.muted);
    drawText(_spentValue, colors.text);
    drawText(_activeLabel, colors.muted);
    drawText(_activeValue, colors.text);

    drawText(_listHeading, colors.text);
    if (_records.empty())
    {
        drawCard(_emptyCard);
        drawText(_emptyTitle, colors.text);
        drawText(_emptyDescription, colors.muted);
    }
    else
    {
        const std::size_t first = _page * RowsPerPage;
        for (std::size_t i = 0; i < _rows.size() && first + i < _records.size(); ++i)
        {
            const auto &row = _rows[i];
            drawCard(row.card);
            drawText(row.vehicle, colors.text);
            drawText(row.dates, colors.muted);
            drawText(row.cost, colors.text);

            auto pill = row.statusPill;
            pill.setFillColor(row.active ? colors.success : colors.accentSoft);
            pill.setOutlineThickness(0.f);
            window.draw(pill);
            drawText(row.status, row.active ? sf::Color::White : colors.accent);
        }
    }

    auto previous = _previousButton;
    previous.setFillColor(_page > 0 ? colors.cardRaised : colors.card);
    previous.setOutlineThickness(1.f);
    previous.setOutlineColor(colors.border);
    window.draw(previous);
    auto next = _nextButton;
    const std::size_t pageCount = std::max<std::size_t>(1, (_records.size() + RowsPerPage - 1) / RowsPerPage);
    next.setFillColor(_page + 1 < pageCount ? colors.cardRaised : colors.card);
    next.setOutlineThickness(1.f);
    next.setOutlineColor(colors.border);
    window.draw(next);
    drawText(_previousText, _page > 0 ? colors.text : colors.muted);
    drawText(_nextText, _page + 1 < pageCount ? colors.text : colors.muted);
    drawText(_pageLabel, colors.muted);

    drawButtons(window);
}

void rentalHistoryScreen::update()
{
    syncLanguage();
    if (_screenLanguage != _referenceSwitch.language())
        applyLanguage();
    else
        refreshFromUser();
}

void rentalHistoryScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleButtonsEvent(event, window))
        return;

    if (const auto *mouseMove = event.getIf<sf::Event::MouseMoved>())
    {
        const sf::Vector2f point = window.mapPixelToCoords(mouseMove->position);
        const auto colors = uiTheme::palette(_referenceSwitch.isDarkTheme());
        _previousButton.setFillColor(_previousButton.getGlobalBounds().contains(point)
                                         ? colors.accentSoft
                                         : colors.cardRaised);
        _nextButton.setFillColor(_nextButton.getGlobalBounds().contains(point)
                                     ? colors.accentSoft
                                     : colors.cardRaised);
    }

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button != sf::Mouse::Button::Left)
            return;
        const sf::Vector2f point = window.mapPixelToCoords(mouse->position);
        if (_previousButton.getGlobalBounds().contains(point))
            changePage(-1);
        else if (_nextButton.getGlobalBounds().contains(point))
            changePage(1);
    }
}
