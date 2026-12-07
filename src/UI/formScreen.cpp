#include "formScreen.hpp"
#include "Localization.hpp"
#include "UiTheme.hpp"
#include "referenceSwitch.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

formScreen::formScreen(referenceSwitch &refSwitch, const sf::Font &font,
                       const std::string &titleKey, const std::string &subtitleKey, float cardHeight)
    : display(refSwitch),
      _font(font),
      _title(font, localizedString(refSwitch.language(), titleKey), 28),
      _subtitle(font, localizedString(refSwitch.language(), subtitleKey), 14),
      _titleKey(titleKey),
      _subtitleKey(subtitleKey),
      _formLanguage(refSwitch.language()),
      _cardHeight(cardHeight)
{
    setCardHeight(cardHeight);
    _title.setStyle(sf::Text::Bold);
}

void formScreen::setCardHeight(float height)
{
    _cardHeight = height;
    _cardPos = {
        (uiTheme::ViewWidth - _cardWidth) * 0.5f,
        (uiTheme::ViewHeight - _cardHeight) * 0.5f
    };
}

void formScreen::addField(const std::string &labelKey, bool masked, const std::string &placeholderKey)
{
    const float fieldX = _cardPos.x + 40.f;
    const float fieldW = _cardWidth - 80.f;
    const float fieldY = _cardPos.y + 158.f + static_cast<float>(_inputFields.size()) * 88.f;

    sf::Text label(_font, localizedString(_referenceSwitch.language(), labelKey), 14);
    label.setPosition({fieldX, fieldY - 24.f});
    _fieldLabels.push_back(std::move(label));
    _labelKeys.push_back(labelKey);

    auto input = std::make_unique<inputBox>(sf::Vector2f{fieldW, 48.f}, sf::Vector2f{fieldX, fieldY}, _font);
    input->setLanguage(_referenceSwitch.language());
    if (masked)
        input->setMasked(true, true);
    if (!placeholderKey.empty())
        input->setPlaceholder(localizedString(_referenceSwitch.language(), placeholderKey));
    _inputFields.push_back(std::move(input));
}

std::string formScreen::getFieldText(std::size_t index) const
{
    if (index >= _inputFields.size() || !_inputFields[index])
        return {};
    return _inputFields[index]->getText();
}

void formScreen::update()
{
    syncLanguage();
    const std::string &lang = _referenceSwitch.language();
    const bool dark = _referenceSwitch.isDarkTheme();

    for (auto &field : _inputFields)
    {
        field->setTheme(dark);
        field->setLanguage(lang);
    }

    if (_formLanguage != lang)
    {
        _formLanguage = lang;
        _title.setString(localizedString(lang, _titleKey));
        _subtitle.setString(localizedString(lang, _subtitleKey));
        for (std::size_t i = 0; i < _fieldLabels.size() && i < _labelKeys.size(); ++i)
            _fieldLabels[i].setString(localizedString(lang, _labelKeys[i]));
    }
}

void formScreen::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (const auto *key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Tab && !_inputFields.empty())
        {
            std::size_t focusedIdx = _inputFields.size();
            for (std::size_t i = 0; i < _inputFields.size(); ++i)
            {
                if (_inputFields[i]->isFocused())
                {
                    focusedIdx = i;
                    break;
                }
            }
            for (auto &f : _inputFields)
                f->setFocus(false);
            const std::size_t nextIdx = (focusedIdx == _inputFields.size()) ? 0 : (focusedIdx + 1) % _inputFields.size();
            _inputFields[nextIdx]->setFocus(true);
            return;
        }

        if (key->code == sf::Keyboard::Key::Enter)
        {
            handleButtonAction(_submitTarget);
            return;
        }
    }

    for (auto &field : _inputFields)
        field->handleEvent(event, window);

    handleReferencesEvent(event, window);
    handleButtonsEvent(event, window);
}

void formScreen::draw(sf::RenderWindow &window) const
{
    const bool dark = _referenceSwitch.isDarkTheme();
    const auto colors = uiTheme::palette(dark);

    // Subtle decorative ambient circles on auth background
    sf::CircleShape orb1(260.f);
    orb1.setPosition({-90.f, -110.f});
    sf::Color c1 = colors.accent;
    c1.a = dark ? 22 : 16;
    orb1.setFillColor(c1);
    window.draw(orb1);

    sf::CircleShape orb2(220.f);
    orb2.setPosition({uiTheme::ViewWidth - 280.f, uiTheme::ViewHeight - 260.f});
    sf::Color c2 = colors.success;
    c2.a = dark ? 18 : 14;
    orb2.setFillColor(c2);
    window.draw(orb2);

    // Main elevated card
    uiTheme::drawShadowedCard(window, _cardPos, {_cardWidth, _cardHeight}, 22.f,
                              colors.card, colors.border, 1.f, colors.shadow);

    // Brand badge
    roundedRectangle logoBox({40.f, 40.f}, 12.f);
    logoBox.setPosition({_cardPos.x + 40.f, _cardPos.y + 32.f});
    logoBox.setFillColor(colors.accent);
    window.draw(logoBox);

    sf::Text logoG(_font, "G", 22);
    logoG.setStyle(sf::Text::Bold);
    logoG.setFillColor(colors.accentText);
    uiTheme::centerTextInRect(logoG, logoBox.getGlobalBounds());
    window.draw(logoG);

    sf::Text brand(_font, "GoTo", 22);
    brand.setStyle(sf::Text::Bold);
    brand.setFillColor(colors.text);
    brand.setPosition({_cardPos.x + 92.f, _cardPos.y + 36.f});
    window.draw(brand);

    // Title & subtitle
    sf::Text title = _title;
    title.setFillColor(colors.text);
    title.setPosition({_cardPos.x + 40.f, _cardPos.y + 84.f});
    window.draw(title);

    sf::Text subtitle = _subtitle;
    subtitle.setFillColor(colors.muted);
    subtitle.setPosition({_cardPos.x + 40.f, _cardPos.y + 118.f});
    window.draw(subtitle);

    // Labels & fields
    for (const auto &lbl : _fieldLabels)
    {
        sf::Text copy = lbl;
        copy.setFillColor(colors.text);
        window.draw(copy);
    }

    for (const auto &field : _inputFields)
        field->draw(window);

    drawReferences(window);
    drawButtons(window);
}
