#pragma once

#include <SFML/System/String.hpp>
#include <array>
#include <string>
#include <string_view>

inline std::string localizedText(const std::string &language, const std::string &source)
{
    struct Entry
    {
        std::string_view en;
        std::string_view ru;
    };
    static constexpr std::array entries{
        Entry{"Welcome back", "С возвращением"},
        Entry{"Create account", "Создать аккаунт"},
        Entry{"Login", "Логин"},
        Entry{"Password", "Пароль"},
        Entry{"Phone number", "Номер телефона"},
        Entry{"Email", "Электронная почта"},
        Entry{"Don't have an account? Sign Up", "Нет аккаунта? Регистрация"},
        Entry{"Already have an account? Sign In", "Уже есть аккаунт? Войти"},
        Entry{"Sign in", "Войти"},
        Entry{"My Profile", "Мой профиль"},
        Entry{"Personal information", "Личная информация"},
        Entry{"Wallet", "Кошелёк"},
        Entry{"Driver license", "Водительское удостоверение"},
        Entry{"Rental history", "История аренды"},
        Entry{"Settings", "Настройки"},
        Entry{"Open Settings", "Открыть настройки"},
        Entry{"Log out", "Выйти"},
        Entry{"Name: ", "Имя: "},
        Entry{"Phone: ", "Телефон: "},
        Entry{"Email: ", "Почта: "},
        Entry{"Not specified", "Не указано"},
        Entry{"Balance: ", "Баланс: "},
        Entry{"Not added", "Не добавлено"},
        Entry{"No: ", "Номер: "},
        Entry{"Cat: ", "Категории: "},
        Entry{" (exp ", " (до "},
        Entry{"Trips: ", "Поездок: "},
        Entry{"Spent: ", "Потрачено: "},
        Entry{"No completed trips yet", "Завершённых поездок ещё нет"},
        Entry{"Language: ", "Язык: "},
        Entry{"Notifications: ", "Уведомления: "},
        Entry{"On", "Вкл."},
        Entry{"Off", "Выкл."},
        Entry{"Manage application preferences", "Управление настройками приложения"},
        Entry{"Manage your preferences", "Настройте приложение"},
        Entry{"Preferences", "Предпочтения"},
        Entry{"Language", "Язык"},
        Entry{"Choose your preferred language", "Выберите язык интерфейса"},
        Entry{"Notifications", "Уведомления"},
        Entry{"Allow application notifications", "Разрешить уведомления приложения"},
        Entry{"Dark theme", "Тёмная тема"},
        Entry{"Use a darker application appearance", "Использовать тёмное оформление"},
        Entry{"Account", "Аккаунт"},
        Entry{"Your account information", "Информация об аккаунте"},
        Entry{"Back to profile", "Вернуться в профиль"},
        Entry{"No authenticated user", "Пользователь не авторизован"},
        Entry{"Login: ", "Логин: "},
        Entry{"Account ID: ", "ID аккаунта: "},
        Entry{"Contact information", "Контактная информация"},
        Entry{"Phone", "Телефон"},
        Entry{"Email address", "Электронная почта"},
        Entry{"Save contact details", "Сохранить контакты"},
        Entry{"Contacts saved.", "Контактные данные сохранены."},
        Entry{"Invalid phone number. Use + and 9-15 digits.", "Некорректный телефон. Используйте + и 9-15 цифр."},
        Entry{"Invalid email address.", "Некорректный адрес электронной почты."},
        Entry{"Language preference saved.", "Язык интерфейса сохранён."},
        Entry{"Notifications enabled.", "Уведомления включены."},
        Entry{"Theme updated.", "Тема обновлена."},
        Entry{"Could not save settings. Please try again.", "Не удалось сохранить настройки. Попробуйте ещё раз."},
        Entry{"Error", "Ошибка"},
        Entry{"Success", "Успешно"},
        Entry{"Notice", "Уведомление"},
        Entry{"Account created successfully!", "Аккаунт успешно создан!"},
        Entry{"Done", "Готово"},
        Entry{"Login: 3-20 characters, letters, digits and _", "Логин: 3-20 символов, буквы, цифры и _"},
        Entry{"Password: at least 6 characters, with a letter and a digit", "Пароль: от 6 символов, буква и цифра"},
        Entry{"This login is already taken", "Такой логин уже занят"},
        Entry{"User not found", "Пользователь не найден"},
        Entry{"Incorrect password", "Неверный пароль"},
    };

    if (language == "ru")
    {
        for (const auto &entry : entries)
            if (source == entry.en)
                return std::string(entry.ru);
    }
    else
    {
        for (const auto &entry : entries)
            if (source == entry.ru)
                return std::string(entry.en);
    }
    return source;
}

inline sf::String localizedString(const std::string &language, const std::string &source)
{
    const std::string value = localizedText(language, source);
    return sf::String::fromUtf8(value.begin(), value.end());
}
