#pragma once
#include "db/Statement.hpp"
#include <string>

// Соединение с SQLite. Путь ":memory:" создаёт базу в памяти (для тестов).
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void exec(const std::string& sql);
    Statement prepare(const std::string& sql);
    long long lastInsertId() const;

private:
    sqlite3* db_ = nullptr;
};
