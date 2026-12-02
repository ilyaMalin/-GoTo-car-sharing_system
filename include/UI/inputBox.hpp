#ifndef INPUTBOX_HPP
#define INPUTBOX_HPP

#include "box.hpp"
#include "caret.hpp"
#include <SFML/Window/Event.hpp>
#include <string>

#define FIRSTINVALIDCHAR 32
#define LASTINVALIDCHAR 127

class inputBox : public box
{
private:
    caret _caret;
    size_t _caretPos = 0;
    std::string _inputText;
    bool _isFocused = false;
    bool _darkTheme = false;
    unsigned int _baseCharacterSize = 0;

    void updateTextScale(const sf::String &);
    void handleKeyPressed(const sf::Keyboard::Key &);
    void handleTextEntered(const sf::Event::TextEntered &);
    void handleMouseClick(sf::Vector2f);
    float caretXForIndex(std::size_t) const;
    void moveCaret();
    void setColorCaret(sf::Color = sf::Color::Black);
    void removeCharacterAtCaret();
    void removeCharacterBeforeCaret();
    void inputCharacter(char32_t &);

public:
    inputBox(sf::Vector2f, sf::Vector2f, const sf::Font &, sf::Color = sf::Color::Black);
    void draw(sf::RenderWindow &) const override;
    void handleEvent(const sf::Event &);
    void handleEvent(const sf::Event &, const sf::RenderWindow &);
    void setColor();
    void setTheme(bool);
    void setFocus(bool);
    sf::FloatRect getBoxBorder() const override;
    const std::string &getText() const;
    void setText(const std::string &);
    bool isFocused() const { return _isFocused; }
};

#endif