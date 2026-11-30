#include "db/AuthService.hpp"
#include "user/UserValidator.hpp"

AuthResult AuthService::registerUser(const std::string& login, const std::string& password) {
    if (!UserValidator::isValidLogin(login)) return AuthResult::InvalidLogin;
    if (!UserValidator::isValidPassword(password)) return AuthResult::WeakPassword;
    if (users_.loginExists(login)) return AuthResult::LoginTaken;

    User user;
    if (!User::create(login, password, user)) return AuthResult::InvalidLogin;
    if (!users_.insert(user)) return AuthResult::LoginTaken;
    return AuthResult::Ok;
}

AuthResult AuthService::login(const std::string& login, const std::string& password,
                              std::unique_ptr<User>& out) {
    auto user = users_.findByLogin(login);
    if (!user) return AuthResult::UserNotFound;
    if (!user->checkPassword(password)) return AuthResult::WrongPassword;

    ActiveHistory h = rentals_.loadHistory(user->getId());
    for (const auto& r : h.records()) user->history().add(r);
    out = std::move(user);
    return AuthResult::Ok;
}

std::string AuthService::message(AuthResult r) {
    switch (r) {
        case AuthResult::Ok:           return "Готово";
        case AuthResult::InvalidLogin: return "Логин: 3-20 символов, буквы, цифры и _";
        case AuthResult::WeakPassword: return "Пароль: от 6 символов, буква и цифра";
        case AuthResult::LoginTaken:   return "Такой логин уже занят";
        case AuthResult::UserNotFound: return "Пользователь не найден";
        case AuthResult::WrongPassword:return "Неверный пароль";
    }
    return "Ошибка";
}
