#pragma once

#include "display.hpp"
#include <SFML/Graphics/Text.hpp>

class mapEntryScreen : public display
{
private:
    const sf::Font &_font;

public:
    mapEntryScreen(referenceSwitch &refSwitch, const sf::Font &font);

    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;
};
