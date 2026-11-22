#pragma once
#include "db/IDbTable.hpp"
#include "db/Database.hpp"
#include "user/User.hpp"
#include <memory>
#include <vector>

// Таблица users: хранит User и всех его наследников (тип в столбце kind)
class TableUser : public IDbTable {
public:
    explicit TableUser(Database& db) : db_(db) {}

    const std::string& tableName() const override { return name_; }
    void createTable() override;

    bool loginExists(const std::string& login);
    bool insert(User& user);                 // false, если логин занят; иначе выдаёт user.id
    bool update(const User& user);           // false, если такого id нет
    bool remove(int id);
    std::unique_ptr<User> findByLogin(const std::string& login);   // nullptr, если нет
    std::unique_ptr<User> findById(int id);
    std::vector<std::unique_ptr<User>> findAll();

private:
    Database& db_;
    std::string name_ = "users";
};
