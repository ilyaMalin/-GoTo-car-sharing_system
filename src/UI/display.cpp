#include "display.hpp"
#include "referenceSwitch.hpp"
#include "Localization.hpp"

void display::syncLanguage()
{
    const std::string language = _referenceSwitch.language();
    if (language == _activeLanguage)
        return;

    _activeLanguage = language;

    for (std::size_t i = 0; i < _references.size() && i < _referenceKeys.size(); ++i)
        _references[i].setString(localizedString(language, _referenceKeys[i]));

    for (std::size_t i = 0; i < _buttonTexts.size() && i < _buttonKeys.size(); ++i)
    {
        _buttonTexts[i].setString(localizedString(language, _buttonKeys[i]));
        const sf::Vector2f position = _buttons[i].getPosition();
        const sf::Vector2f size = _buttons[i].getSize();
        const auto bounds = _buttonTexts[i].getLocalBounds();
        _buttonTexts[i].setPosition({position.x + (size.x - bounds.size.x) / 2.f - bounds.position.x,
                                     position.y + (size.y - bounds.size.y) / 2.f - bounds.position.y});
    }
}

void display::addReference(const sf::Font &font, const std::string &text, unsigned int characterSize, sf::Vector2f position, STATEWIN target)
{
    this->_references.emplace_back(font, localizedString(_referenceSwitch.language(), text), characterSize);

    this->_references.back().setPosition(position);
    this->_references.back().setFillColor(_defaultColor);

    this->_referenceTargets.push_back(target);
    this->_referenceKeys.push_back(text);
}

void display::drawReferences(sf::RenderWindow &window) const
{
    for (const auto &reference : _references)
    {
        window.draw(reference);
    }
}

bool display::handleReferencesEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseMoved>())
    {
        const auto mousePosition = window.mapPixelToCoords(mouse->position);

        for (auto &reference : _references)
        {
            if (reference.getGlobalBounds().contains(mousePosition))
            {
                reference.setFillColor(this->_hoverColor);
            }
            else
            {
                reference.setFillColor(this->_defaultColor);
            }
        }
    }
    else if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const auto mousePosition = window.mapPixelToCoords(mouse->position);

        for (size_t i = 0; i < this->_references.size(); ++i)
        {
            if (this->_references[i].getGlobalBounds().contains(mousePosition))
            {
                this->_referenceSwitch.setStateWin(_referenceTargets[i]);
                return true;
            }
        }
    }

    return false;
}

void display::addButton(const sf::Font &font, const std::string &text, unsigned int characterSize, sf::Vector2f position, sf::Vector2f size, STATEWIN target)
{
    this->_buttons.emplace_back(size);
    this->_buttons.back().setPosition(position);
    this->_buttons.back().setOutlineThickness(0.f);
    this->_buttons.back().setFillColor(this->_buttonColor);

    this->_buttonTexts.emplace_back(font, localizedString(_referenceSwitch.language(), text), characterSize);

    const auto bounds = this->_buttonTexts.back().getLocalBounds();

    this->_buttonTexts.back().setPosition({position.x + (size.x - bounds.size.x) / 2.f - bounds.position.x,
                                           position.y + (size.y - bounds.size.y) / 2.f - bounds.position.y});

    this->_buttonTexts.back().setFillColor(this->_buttonTextColor);

    this->_buttonTargets.push_back(target);
    this->_buttonKeys.push_back(text);
}

void display::drawButtons(sf::RenderWindow &window) const
{
    for (size_t i = 0; i < this->_buttons.size(); ++i)
    {
        window.draw(this->_buttons[i]);
        window.draw(this->_buttonTexts[i]);
    }
}

bool display::handleButtonsEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *mouse = event.getIf<sf::Event::MouseMoved>())
    {
        const auto mousePosition = window.mapPixelToCoords(mouse->position);

        for (auto &button : this->_buttons)
        {
            if (button.getGlobalBounds().contains(mousePosition))
            {
                button.setFillColor(this->_buttonHoverColor);
            }
            else
            {
                button.setFillColor(this->_buttonColor);
            }
        }
    }
    else if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const auto mousePosition = window.mapPixelToCoords(mouse->position);

        for (size_t i = 0; i < this->_buttons.size(); ++i)
        {
            if (this->_buttons[i].getGlobalBounds().contains(mousePosition))
            {
                this->handleButtonAction(this->_buttonTargets[i]);
                return true;
            }
        }
    }

    return false;
}

void display::handleButtonAction(STATEWIN target)
{
    _referenceSwitch.setStateWin(target);
}
