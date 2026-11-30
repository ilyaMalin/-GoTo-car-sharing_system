#ifndef FORMSCREEN_HPP
#define FORMSCREEN_HPP

#include "display.hpp"
#include "stateWin.hpp"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <vector>
#include <memory>
#include <string>
#include <cstddef>

class formScreen : public display
{
protected:
    sf::RectangleShape _screenBackground;
    roundedRectangle _background;
    sf::Text _brand;
    sf::Text _title;
    std::string _titleKey;
    float _titleY = 0.f;
    std::string _formLanguage;
    std::vector<std::string> _labelKeys;

    std::vector<std::unique_ptr<inputBox>> _inputFields;
    std::vector<textBox> _labels;

public:
    formScreen(referenceSwitch &, const sf::Font &, const std::string &, sf::Vector2f);
    void draw(sf::RenderWindow &) const override;
    void update() override;
    void handleEvent(const sf::Event &, const sf::RenderWindow &) override;
    void addField(sf::Vector2f, sf::Vector2f, const sf::Font &, const std::string &);
    std::string getFieldText(std::size_t index) const;
};

#endif
