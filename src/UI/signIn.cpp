#include "signIn.hpp"
#include "referenceSwitch.hpp"
#include "database.hpp"

signIn::signIn(referenceSwitch &refSwitch, sf::Vector2f boxSize, sf::Vector2f boxPosition, const sf::Font &font)
    : formScreen(refSwitch, font, "Welcome back", {0.f, 255.f})
{
    const float fieldStep = boxSize.y * (1.f + CHARSCALEINTOBOX) + 45.f;

    addField(boxSize, boxPosition, font, "Login");
    addField(boxSize, {boxPosition.x, boxPosition.y + fieldStep}, font, "Password");
    addReference(font, "Don't have an account? Sign Up", static_cast<unsigned int>(boxSize.y * CHARSCALEINTOBOX * 0.6f), {boxPosition.x, boxPosition.y + fieldStep + boxSize.y + 25.f}, STATEWIN::SIGNUP);
    addButton(font, "Sign in", 24, {boxPosition.x, boxPosition.y + fieldStep * 2.f}, {boxSize.x, 60.f}, STATEWIN::PROFILE);
}

void signIn::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::PROFILE && !loginUser(getFieldText(0), getFieldText(1)))
        return;

    display::handleButtonAction(target);
}
