#include "signUp.hpp"
#include "db/AuthService.hpp"
#include "referenceSwitch.hpp"
#include "user/UserValidator.hpp"

signUp::signUp(referenceSwitch &refSwitch, sf::Vector2f /*boxSize*/, sf::Vector2f /*boxPosition*/, const sf::Font &font)
    : formScreen(refSwitch, font, "Create account", "Create your GoTo account", 560.f)
{
    addField("Login", false);
    addField("Password", true);
    addField("Phone number", false, "Optional");

    const float x = cardPosition().x + 40.f;
    const float w = cardWidth() - 80.f;
    const float btnY = cardPosition().y + 428.f;

    addButton(font, "Create account", 17, {x, btnY}, {w, 48.f}, STATEWIN::PROFILE, ButtonStyle::Primary);
    addReference(font, "Already have an account? Sign In", 14, {x, btnY + 64.f}, STATEWIN::SIGNIN);
}

void signUp::handleButtonAction(STATEWIN target)
{
    if (target == STATEWIN::PROFILE)
    {
        const std::string &login = getFieldText(0);
        const std::string &password = getFieldText(1);
        const std::string &phone = getFieldText(2);
        if (!phone.empty() && !UserValidator::isValidPhone(phone))
        {
            _referenceSwitch.notify("Invalid phone number. Use + and 9-15 digits.", NotifyType::Error);
            return;
        }

        const AuthResult regRes = _referenceSwitch.auth().registerUser(login, password);
        if (regRes != AuthResult::Ok)
        {
            _referenceSwitch.notify(AuthService::message(regRes), NotifyType::Error);
            return;
        }

        std::unique_ptr<User> createdUser;
        const AuthResult loginRes = _referenceSwitch.auth().login(login, password, createdUser);
        if (loginRes != AuthResult::Ok || !createdUser)
        {
            _referenceSwitch.notify(AuthService::message(loginRes), NotifyType::Error);
            return;
        }

        bool phoneSaveFailed = false;
        if (!phone.empty())
        {
            createdUser->profile().setPhone(phone);
            phoneSaveFailed = !_referenceSwitch.auth().saveUser(*createdUser);
        }

        _referenceSwitch.setCurrentUser(std::move(createdUser));
        if (phoneSaveFailed)
            _referenceSwitch.notify("Could not save settings. Please try again.", NotifyType::Error);
        else
            _referenceSwitch.notify("Аккаунт успешно создан!", NotifyType::Success, 2.5f);
    }

    display::handleButtonAction(target);
}
