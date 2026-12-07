#include "signIn.hpp"
#include "db/AuthService.hpp"
#include "referenceSwitch.hpp"

signIn::signIn(referenceSwitch &refSwitch, sf::Vector2f /*boxSize*/, sf::Vector2f /*boxPosition*/, const sf::Font &font)
    : formScreen(refSwitch, font, "Welcome back", "Sign in to continue your trips", 470.f)
{
    addField("Login", false);
    addField("Password", true);

    const float x = cardPosition().x + 40.f;
    const float w = cardWidth() - 80.f;
    const float btnY = cardPosition().y + 340.f;

    addButton(font, "Sign in", 17, {x, btnY}, {w, 48.f}, STATEWIN::PROFILE, ButtonStyle::Primary);
    addReference(font, "Don't have an account? Sign Up", 14, {x, btnY + 64.f}, STATEWIN::SIGNUP);
}

void signIn::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::PROFILE)
    {
        std::unique_ptr<User> loggedUser;
        const AuthResult res = _referenceSwitch.auth().login(
            getFieldText(0), getFieldText(1), loggedUser);
        if (res != AuthResult::Ok || !loggedUser)
        {
            _referenceSwitch.notify(AuthService::message(res), NotifyType::Error);
            return;
        }

        _referenceSwitch.setCurrentUser(std::move(loggedUser));
    }

    display::handleButtonAction(target);
}
