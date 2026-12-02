#pragma once

#include "display.hpp"
#include "roundedRectangle.hpp"
#include "user/ActiveHistory.hpp"
#include <SFML/Graphics/Text.hpp>
#include <array>
#include <string>
#include <vector>

class rentalHistoryScreen : public display
{
private:
    struct RentalRow
    {
        roundedRectangle card;
        roundedRectangle statusPill;
        sf::Text vehicle;
        sf::Text dates;
        sf::Text cost;
        sf::Text status;
        bool active = false;

        explicit RentalRow(const sf::Font &font);
    };

    sf::Text _title;
    sf::Text _subtitle;
    sf::Text _statsHeading;
    sf::Text _countLabel;
    sf::Text _countValue;
    sf::Text _spentLabel;
    sf::Text _spentValue;
    sf::Text _activeLabel;
    sf::Text _activeValue;
    sf::Text _listHeading;
    sf::Text _emptyTitle;
    sf::Text _emptyDescription;
    sf::Text _pageLabel;

    std::array<roundedRectangle, 3> _statCards;
    roundedRectangle _emptyCard;
    roundedRectangle _previousButton;
    roundedRectangle _nextButton;
    sf::Text _previousText;
    sf::Text _nextText;

    std::array<RentalRow, 4> _rows;
    std::vector<RentalRecord> _records;
    std::size_t _page = 0;
    static constexpr std::size_t RowsPerPage = 4;
    std::string _screenLanguage;

    void applyLanguage();
    void refreshFromUser();
    void refreshRows();
    void changePage(int delta);

public:
    rentalHistoryScreen(referenceSwitch &, const sf::Font &);

    void onEnter();
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};
