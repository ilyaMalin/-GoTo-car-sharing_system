#ifndef PROFILE_HPP
#define PROFILE_HPP

#include "display.hpp"
#include "user/User.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <vector>

class profile : public display
{
private:
    sf::Text _title;

    std::vector<roundedRectangle> _sections;
    std::vector<sf::Text> _sectionTitles;
    std::vector<sf::Text> _sectionContents;

    sf::Color _sectionColor{247, 249, 252};
    sf::Color _cardOutline{220, 225, 232};
    sf::Color _titleColor{35, 45, 60};
    sf::Color _textColor{90, 100, 115};

    void addSection(const sf::Font &, const std::string &, const std::string &, sf::Vector2f, sf::Vector2f);

public:
    profile(referenceSwitch &, const sf::Font &);

    void setUser(const User *);
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
};

#endif
