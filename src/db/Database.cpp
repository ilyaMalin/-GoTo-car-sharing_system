#include "db/Database.hpp"
#include "db/DbError.hpp"
#include <sqlite3.h>

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        std::string msg = db_ ? sqlite3_errmsg(db_) : "не удалось открыть базу";
        if (db_) sqlite3_close(db_);
        throw DbError("SQLite: " + msg);
    }
    exec("PRAGMA foreign_keys = ON");
}

Database::~Database() {
    if (db_) sqlite3_close(db_);
}

void Database::exec(const std::string& sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "ошибка SQL";
        sqlite3_free(err);
        throw DbError("SQL: " + msg);
    }
}

Statement Database::prepare(const std::string& sql) {
    return Statement(db_, sql);
}

long long Database::lastInsertId() const {
    return sqlite3_last_insert_rowid(db_);
}
