#include "signUp.hpp"
#include "db/AuthService.hpp"
#include "referenceSwitch.hpp"
#include "user/UserValidator.hpp"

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