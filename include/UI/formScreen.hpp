#ifndef FORMSCREEN_HPP
#define FORMSCREEN_HPP

#include "display.hpp"
#include "inputBox.hpp"
#include "roundedRectangle.hpp"
#include "stateWin.hpp"
#include <SFML/Graphics/Text.hpp>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class formScreen : public display
{
protected:
    const sf::Font &_font;
    sf::Text _title;
    sf::Text _subtitle;
    std::string _titleKey;
    std::string _subtitleKey;
    std::string _formLanguage;

    float _cardWidth = 460.f;
    float _cardHeight = 520.f;
    sf::Vector2f _cardPos{};

    std::vector<std::unique_ptr<inputBox>> _inputFields;
    std::vector<sf::Text> _fieldLabels;
    std::vector<std::string> _labelKeys;

    STATEWIN _submitTarget = STATEWIN::PROFILE;

    void setCardHeight(float height);

public:
    formScreen(referenceSwitch &refSwitch, const sf::Font &font,
               const std::string &titleKey, const std::string &subtitleKey, float cardHeight = 520.f);

    void draw(sf::RenderWindow &window) const override;
    void update() override;
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window) override;

    void addField(const std::string &labelKey, bool masked = false, const std::string &placeholderKey = "");
    std::string getFieldText(std::size_t index) const;
    sf::Vector2f cardPosition() const { return _cardPos; }
    float cardWidth() const { return _cardWidth; }
};

#endif
