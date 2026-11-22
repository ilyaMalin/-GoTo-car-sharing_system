#pragma once
#include <string>

// Интерфейс таблицы БД (в ListClass.md: *DB). От него наследуются TableUser, TableRental,
// а TableVehicle сделает тот, кто отвечает за транспорт.
class IDbTable {
public:
    virtual ~IDbTable() = default;
    virtual const std::string& tableName() const = 0;
    virtual void createTable() = 0;   // CREATE TABLE IF NOT EXISTS ...
};
