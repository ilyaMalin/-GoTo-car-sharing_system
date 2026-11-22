#pragma once
#include <string>

struct sqlite3;
struct sqlite3_stmt;

// Подготовленный SQL-запрос (закрывается сам в деструкторе)
class Statement {
public:
    Statement(sqlite3* db, const std::string& sql);
    ~Statement();
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement(Statement&& other) noexcept;
    Statement& operator=(Statement&& other) noexcept;

    // Номера параметров (?) начинаются с 1
    Statement& bindInt(int index, int value);
    Statement& bindInt64(int index, long long value);
    Statement& bindDouble(int index, double value);
    Statement& bindText(int index, const std::string& value);

    bool step();        // true, если получена строка результата
    void reset();

    // Номера столбцов начинаются с 0
    int columnInt(int index) const;
    long long columnInt64(int index) const;
    double columnDouble(int index) const;
    std::string columnText(int index) const;

private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* stmt_ = nullptr;
};
