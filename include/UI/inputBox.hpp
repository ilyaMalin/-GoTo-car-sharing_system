#ifndef INPUTBOX_HPP
#define INPUTBOX_HPP

#include "box.hpp"
#include "caret.hpp"
#include "roundedRectangle.hpp"
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <SFML/Window/Event.hpp>
#include <cstddef>
#include <string>

class inputBox : public box
{
private:
    caret _caret;
    std::size_t _caretPos = 0; // UTF-32 codepoint index
    std::size_t _scrollOffset = 0;
    std::string _inputText;
    sf::String _placeholder;
    bool _isFocused = false;
    bool _darkTheme = false;
    bool _masked = false;
    bool _revealed = false;
    bool _showMaskToggle = false;
    std::string _language = "ru";
    unsigned int _fontSize = 17;

    sf::FloatRect toggleBounds() const;
    sf::String displayString() const;
    void syncVisibleText();
    float caretXForIndex(std::size_t codepointIndex) const;
    void moveCaret();
    void handleKeyPressed(const sf::Event::KeyPressed &key);
    void handleTextEntered(const sf::Event::TextEntered &text);
    void handleMouseClick(sf::Vector2f pos);
    void removeCharacterAtCaret();
    void removeCharacterBeforeCaret();
    void insertCodepoint(char32_t codepoint);

public:
    inputBox(sf::Vector2f size, sf::Vector2f pos, const sf::Font &font, sf::Color color = sf::Color::Black);

    void draw(sf::RenderWindow &window) const override;
    void handleEvent(const sf::Event &event);
    void handleEvent(const sf::Event &event, const sf::RenderWindow &window);
    void setColor();
    void setTheme(bool dark);
    void setFocus(bool focus);
    void setPlaceholder(const sf::String &placeholder);
    void setMasked(bool masked, bool showToggle = true);
    void setLanguage(const std::string &language);

    sf::FloatRect getBoxBorder() const override;
    const std::string &getText() const;
    void setText(const std::string &text);
    bool isFocused() const { return _isFocused; }
};

#endif
