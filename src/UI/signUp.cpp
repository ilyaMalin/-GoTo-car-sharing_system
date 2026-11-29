#include "signUp.hpp"
#include "referenceSwitch.hpp"
#include "database.hpp"

signUp::signUp(referenceSwitch &referenceSwitch, sf::Vector2f boxSize, sf::Vector2f boxPosition, const sf::Font &font)
    : formScreen(referenceSwitch, font, "Create account", {0.f, 255.f})
{
    const float fieldStep = boxSize.y * (1.f + CHARSCALEINTOBOX) + 45.f;

    addField(boxSize, boxPosition, font, "Login");
    addField(boxSize, {boxPosition.x, boxPosition.y + fieldStep}, font, "Password");
    addField(boxSize, {boxPosition.x, boxPosition.y + 2.f * fieldStep}, font, "Phone number");
    addReference(font, "Already have an account? Sign In", static_cast<unsigned int>(boxSize.y * CHARSCALEINTOBOX * 0.6f), {boxPosition.x, boxPosition.y + fieldStep * 2.f + boxSize.y + 25.f}, STATEWIN::SIGNIN);
    addButton(font, "Create account", 24, {boxPosition.x, boxPosition.y + fieldStep * 3.f}, {boxSize.x, 60.f}, STATEWIN::PROFILE);
}

void signUp::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::PROFILE && !registerUser(getFieldText(0), getFieldText(1), getFieldText(2)))
    {
        return;
    }

    display::handleButtonAction(target);
}
