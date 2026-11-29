#include "formScreen.hpp"
#include "referenceSwitch.hpp"
#include <SFML/Window/Mouse.hpp>

formScreen::formScreen(referenceSwitch &referenceSwitch, const sf::Font &font, const std::string &titleText, sf::Vector2f titlePosition)
    : display(referenceSwitch), _screenBackground({800.f, 1200.f}), _background({660.f, 1000.f}, 34.f),
      _brand(font, "GoTo", 48), _title(font, titleText, 54)
{
    _screenBackground.setPosition({0.f, 0.f});
    _screenBackground.setFillColor({239, 243, 248});

    _background.setPosition({70.f, 70.f});
    _background.setFillColor(sf::Color::White);
    _background.setOutlineThickness(2.f);
    _background.setOutlineColor({218, 225, 234});

    _brand.setFillColor({35, 105, 170});
    auto brandBounds = _brand.getLocalBounds();
    _brand.setOrigin({brandBounds.position.x + brandBounds.size.x / 2.f,
                      brandBounds.position.y + brandBounds.size.y / 2.f});
    _brand.setPosition({400.f, 155.f});

    _title.setFillColor({35, 45, 60});
    auto titleBounds = _title.getLocalBounds();
    _title.setOrigin({titleBounds.position.x + titleBounds.size.x / 2.f,
                      titleBounds.position.y});
    _title.setPosition({400.f, titlePosition.y});
}

void formScreen::addField(sf::Vector2f size, sf::Vector2f position, const sf::Font &font, const std::string &labelText)
{
    _inputFields.push_back(std::make_unique<inputBox>(size, position, font));

    const float textSize = size.y * CHARSCALEINTOBOX - 15.f;
    const sf::Vector2f labelPosition{position.x, position.y - textSize - 25.f};
    _labels.emplace_back(font, labelText, textSize, labelPosition);
}

void formScreen::draw(sf::RenderWindow &window) const
{
    window.draw(_screenBackground);
    window.draw(_background);
    window.draw(_brand);
    window.draw(_title);

    for (const auto &inputField : _inputFields)
    {
        inputField->draw(window);
    }

    for (const auto &label : _labels)
    {
        label.draw(window);
    }

    drawReferences(window);
    drawButtons(window);
}

void formScreen::update()
{
    for (auto &inputField : _inputFields)
    {
        inputField->setColor();
    }
}

void formScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (handleReferencesEvent(event, window) || handleButtonsEvent(event, window))
        return;

    if (const auto *mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button != sf::Mouse::Button::Left)
            return;

        const sf::Vector2f mousePosition = window.mapPixelToCoords(mouse->position);
        int clickedIndex = -1;

        for (std::size_t i = 0; i < _inputFields.size(); ++i)
        {
            if (_inputFields[i]->getBoxBorder().contains(mousePosition))
            {
                clickedIndex = static_cast<int>(i);
                break;
            }
        }

        for (std::size_t i = 0; i < _inputFields.size(); ++i)
        {
            _inputFields[i]->setFocus(static_cast<int>(i) == clickedIndex);
        }
    }

    for (auto &inputField : _inputFields)
    {
        inputField->handleEvent(event);
    }
}

std::string formScreen::getFieldText(std::size_t index) const
{
    if (index >= _inputFields.size())
        return {};

    return _inputFields[index]->getText();
}
