#pragma once
#include <stdexcept>

// Ошибка работы с базой данных
class DbError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
