#pragma once
#include "db/TableUser.hpp"
#include "db/TableRental.hpp"
#include <memory>
#include <string>

enum class AuthResult {
    Ok,
    InvalidLogin,
    WeakPassword,
    LoginTaken,
    UserNotFound,
    WrongPassword
};

// Регистрация и вход: то, что вызывают формы signUp и signIn
class AuthService {
public:
    AuthService(TableUser& users, TableRental& rentals) : users_(users), rentals_(rentals) {}

    AuthResult registerUser(const std::string& login, const std::string& password);
    AuthResult login(const std::string& login, const std::string& password,
                     std::unique_ptr<User>& out);

    // Текст ошибки для показа на форме
    static std::string message(AuthResult result);

private:
    TableUser& users_;
    TableRental& rentals_;
};
