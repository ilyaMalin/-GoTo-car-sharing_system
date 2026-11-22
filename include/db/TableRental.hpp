#pragma once
#include "db/IDbTable.hpp"
#include "db/Database.hpp"
#include "user/ActiveHistory.hpp"

// Таблица rentals: история аренд пользователей (связана с users по user_id)
class TableRental : public IDbTable {
public:
    explicit TableRental(Database& db) : db_(db) {}

    const std::string& tableName() const override { return name_; }
    void createTable() override;      // вызывать ПОСЛЕ TableUser::createTable()

    void insert(int userId, const RentalRecord& record);
    bool finishActive(int userId, std::time_t end, double cost);
    ActiveHistory loadHistory(int userId);

private:
    Database& db_;
    std::string name_ = "rentals";
};
