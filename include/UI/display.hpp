#ifndef DISPLAY_HPP
#define DISPLAY_HPP

#include "roundedRectangle.hpp"
#include "stateWin.hpp"
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>
#include <string>
#include <vector>

class referenceSwitch;

enum class ButtonStyle
{
    Primary,
    Secondary,
    Danger,
    Ghost
};

class display
{
protected:
    struct ButtonItem
    {
        roundedRectangle shape;
        sf::Text label;
        STATEWIN target;
        std::string key;
        ButtonStyle style = ButtonStyle::Primary;
    };

    struct ReferenceItem
    {
        sf::Text label;
        STATEWIN target;
        std::string key;
    };

    referenceSwitch &_referenceSwitch;
    std::vector<ButtonItem> _buttons;
    std::vector<ReferenceItem> _references;
    std::string _activeLanguage;

    void syncLanguage();
    void drawReferences(sf::RenderWindow &window) const;
    bool handleReferencesEvent(const sf::Event &event, const sf::RenderWindow &window);
    void drawButtons(sf::RenderWindow &window) const;
    bool handleButtonsEvent(const sf::Event &event, const sf::RenderWindow &window);

    void drawSidebar(sf::RenderWindow &window, const sf::Font &font, STATEWIN activeScreen) const;
    bool handleSidebarEvent(const sf::Event &event, const sf::RenderWindow &window);
    void drawHeader(sf::RenderWindow &window, const sf::Font &font,
                    const std::string &titleKey, const std::string &subtitleKey) const;

public:
    explicit display(referenceSwitch &refSwitch) : _referenceSwitch(refSwitch) {}
    virtual void draw(sf::RenderWindow &window) const = 0;
    virtual void update() = 0;
    virtual void handleEvent(const sf::Event &event, const sf::RenderWindow &window) = 0;
    virtual ~display() = default;

    void addReference(const sf::Font &font, const std::string &key, unsigned int charSize,
                      sf::Vector2f position, STATEWIN target);
    void addButton(const sf::Font &font, const std::string &key, unsigned int charSize,
                   sf::Vector2f position, sf::Vector2f size, STATEWIN target,
                   ButtonStyle style = ButtonStyle::Primary);
    virtual void handleButtonAction(STATEWIN target);
};

#endif
