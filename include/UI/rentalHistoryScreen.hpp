#pragma once

#include "display.hpp"
#include "user/ActiveHistory.hpp"
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <vector>

class rentalHistoryScreen : public display
{
private:
    const sf::Font &_font;
    std::vector<RentalRecord> _records;
    std::size_t _page = 0;
    static constexpr std::size_t RowsPerPage = 4;

    int _totalTrips = 0;
    double _totalSpent = 0.0;
    bool _hasActive = false;

    void refreshFromUser();
    void changePage(int delta);

public:
    rentalHistoryScreen(referenceSwitch &refSwitch, const sf::Font &font);

    void onEnter();
    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
};
