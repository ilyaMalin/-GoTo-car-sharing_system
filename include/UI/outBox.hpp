#ifndef OUTBOX_HPP
#define OUTBOX_HPP

#include "box.hpp"
#include <string>

class outBox : public box
{
private:
    bool _isVisible = false;

public:
    outBox(sf::Vector2f, sf::Vector2f, const sf::Font &);
    void draw(sf::RenderWindow &) const override;
    void setOutText(const std::string &);
    void setVisible(bool);
};

#endif
