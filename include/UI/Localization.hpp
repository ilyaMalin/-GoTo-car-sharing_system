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
        Entry{"No completed trips yet", "Завершённых поездок пока нет"},
        Entry{"Language: ", "Язык: "},
        Entry{"Notifications: ", "Уведомления: "},
        Entry{"On", "Вкл."},
        Entry{"Off", "Выкл."},
        Entry{"View history", "Открыть историю"},
        Entry{"Manage application preferences", "Управление настройками приложения"},
        Entry{"Manage your preferences", "Настройте приложение"},
        Entry{"Manage license", "Управление правами"},
        Entry{"Add your driving document to unlock car rentals", "Добавьте водительское удостоверение, чтобы арендовать автомобиль"},
        Entry{"License details", "Данные удостоверения"},
        Entry{"Document number", "Номер удостоверения"},
        Entry{"Categories", "Категории"},
        Entry{"Expiry year", "Год окончания действия"},
        Entry{"Use letters, numbers, spaces, - or /", "Используйте буквы, цифры, пробелы, - или /"},
        Entry{"For example: B, C or BE", "Например: B, C или BE"},
        Entry{"Enter the year shown on your license", "Укажите год, напечатанный в удостоверении"},
        Entry{"Save license", "Сохранить удостоверение"},
        Entry{"Remove license", "Удалить удостоверение"},
        Entry{"License valid", "Удостоверение действительно"},
        Entry{"License expired", "Срок действия истёк"},
        Entry{"Enter a valid document number (4-32 characters).", "Введите корректный номер удостоверения (4–32 символа)."},
        Entry{"Enter at least one license category.", "Укажите хотя бы одну категорию."},
        Entry{"Enter a four-digit expiry year.", "Введите год окончания действия из четырёх цифр."},
        Entry{"Expiry year must be a valid year.", "Укажите корректный год окончания действия."},
        Entry{"Could not save license. Please try again.", "Не удалось сохранить удостоверение. Попробуйте ещё раз."},
        Entry{"License information saved.", "Данные удостоверения сохранены."},
        Entry{"License removed.", "Удостоверение удалено."},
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
        Entry{"Аккаунт успешно создан!", "Account created successfully!"},
        Entry{"Готово", "Done"},
        Entry{"Логин: 3-20 символов, буквы, цифры и _", "Login: 3-20 characters, letters, digits and _"},
        Entry{"Пароль: от 6 символов, буква и цифра", "Password: at least 6 characters, with a letter and a digit"},
        Entry{"Такой логин уже занят", "This login is already taken"},
        Entry{"Пользователь не найден", "User not found"},
        Entry{"Неверный пароль", "Incorrect password"},
        Entry{"Your balance, ready for the next ride", "Ваш баланс для следующих поездок"},
        Entry{"AVAILABLE BALANCE", "ДОСТУПНЫЙ БАЛАНС"},
        Entry{"Ready to pay for your next trip", "Средства готовы к оплате поездки"},
        Entry{"Add funds", "Пополнить баланс"},
        Entry{"Choose an amount or enter your own", "Выберите сумму или введите свою"},
        Entry{"Top-up amount", "Сумма пополнения"},
        Entry{"Demo top-up: no real payment is processed.", "Демо-пополнение: реальные платежи пока не подключены."},
        Entry{"Top up wallet", "Пополнить кошелёк"},
        Entry{"Enter an amount from 0.01 to 10000 BYN.", "Введите сумму от 0,01 до 10000 BYN."},
        Entry{"The amount could not be added.", "Не удалось добавить эту сумму."},
        Entry{"Could not save wallet balance. Please try again.", "Не удалось сохранить баланс. Попробуйте ещё раз."},
        Entry{"Demo balance updated.", "Демо-баланс успешно пополнен."},
        Entry{"Top up", "Пополнить"},
        Entry{"Every trip, in one place", "Все ваши поездки в одном месте"},
        Entry{"Your activity", "Ваша активность"},
        Entry{"TOTAL TRIPS", "ВСЕГО ПОЕЗДОК"},
        Entry{"TOTAL SPENT", "ПОТРАЧЕНО ВСЕГО"},
        Entry{"ACTIVE RENTAL", "ТЕКУЩАЯ АРЕНДА"},
        Entry{"Recent trips", "Последние поездки"},
        Entry{"No trips yet", "Поездок пока нет"},
        Entry{"Your completed and active rentals will appear here.", "Завершённые и текущие аренды будут отображаться здесь."},
        Entry{"Vehicle #", "Автомобиль №"},
        Entry{"Started: ", "Начало: "},
        Entry{"Finished: ", "Завершение: "},
        Entry{"In progress", "В процессе"},
        Entry{"Completed", "Завершена"},
        Entry{"Yes", "Да"},
        Entry{"No", "Нет"},
        Entry{"Find a car", "Найти автомобиль"},
        Entry{"Choose how you want to discover available cars", "Выберите способ поиска доступных автомобилей"},
        Entry{"Interactive map", "Интерактивная карта"},
        Entry{"Explore the area and see available cars\nright where they are parked.", "Изучайте район и смотрите, где\nнаходятся доступные автомобили."},
        Entry{"IN DEVELOPMENT", "В РАЗРАБОТКЕ"},
        Entry{"Search by address", "Поиск по адресу"},
        Entry{"Enter a pickup address and discover cars\navailable within a 200 m radius.", "Укажите адрес подачи и найдите машины\nв радиусе 200 метров."},
        Entry{"200 m radius", "Радиус 200 м"},
        Entry{"COMING SOON", "СКОРО"},
        Entry{"Find your next ride", "Найдите автомобиль \nдля следующей поездки"},
        Entry{"Explore nearby cars on the interactive map", "Посмотрите доступные автомобили на карте"},
        Entry{"Completed trips: ", "Завершённых поездок: "},
        Entry{"Categories: ", "Категории: "},
        Entry{"Expires: ", "Действует до: "},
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
