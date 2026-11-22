#include "db/TableUser.hpp"
#include "user/Admin.hpp"
#include "user/VipUser.hpp"
#include "user/Support.hpp"

namespace {

const char* kColumns =
    "id, login, password_hash, kind, first_name, last_name, phone, email, "
    "license_number, license_categories, license_expiry, balance, "
    "language, notifications, dark_theme";

std::unique_ptr<User> fromRow(const Statement& s) {
    int id = s.columnInt(0);
    std::string login = s.columnText(1);
    std::string hash = s.columnText(2);
    std::string kind = s.columnText(3);

    std::unique_ptr<User> u;
    if (kind == "admin")        u = std::make_unique<Admin>(id, login, hash);
    else if (kind == "vip")     u = std::make_unique<VipUser>(id, login, hash);
    else if (kind == "support") u = std::make_unique<Support>(id, login, hash);
    else                        u = std::make_unique<User>(id, login, hash);

    u->profile() = UserProfile(s.columnText(4), s.columnText(5), s.columnText(6), s.columnText(7));
    u->license() = DriverLicense(s.columnText(8), s.columnText(9), s.columnInt(10));
    u->wallet() = Wallet(s.columnDouble(11));
    u->settings().language = s.columnText(12);
    u->settings().notifications = s.columnInt(13) != 0;
    u->settings().darkTheme = s.columnInt(14) != 0;
    return u;
}

void bindUser(Statement& st, const User& u) {
    st.bindText(1, u.getLogin())
      .bindText(2, u.passwordHash())
      .bindText(3, u.kind())
      .bindText(4, u.profile().firstName())
      .bindText(5, u.profile().lastName())
      .bindText(6, u.profile().phone())
      .bindText(7, u.profile().email())
      .bindText(8, u.license().number())
      .bindText(9, u.license().categories())
      .bindInt(10, u.license().expiryYear())
      .bindDouble(11, u.wallet().balance());
}

}

void TableUser::createTable() {
    db_.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " login TEXT NOT NULL UNIQUE,"
        " password_hash TEXT NOT NULL,"
        " kind TEXT NOT NULL DEFAULT 'user',"
        " first_name TEXT NOT NULL DEFAULT '',"
        " last_name TEXT NOT NULL DEFAULT '',"
        " phone TEXT NOT NULL DEFAULT '',"
        " email TEXT NOT NULL DEFAULT '',"
        " license_number TEXT NOT NULL DEFAULT '',"
        " license_categories TEXT NOT NULL DEFAULT '',"
        " license_expiry INTEGER NOT NULL DEFAULT 0,"
        " balance REAL NOT NULL DEFAULT 0,"
        " language TEXT NOT NULL DEFAULT 'ru',"
        " notifications INTEGER NOT NULL DEFAULT 1,"
        " dark_theme INTEGER NOT NULL DEFAULT 0)");
}

bool TableUser::loginExists(const std::string& login) {
    Statement st = db_.prepare("SELECT 1 FROM users WHERE login = ?");
    st.bindText(1, login);
    return st.step();
}

bool TableUser::insert(User& user) {
    if (loginExists(user.getLogin())) return false;
    Statement st = db_.prepare(
        "INSERT INTO users (login, password_hash, kind, first_name, last_name, phone, email,"
        " license_number, license_categories, license_expiry, balance, language, notifications, dark_theme)"
        " VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    bindUser(st, user);
    st.bindText(12, user.settings().language)
      .bindInt(13, user.settings().notifications ? 1 : 0)
      .bindInt(14, user.settings().darkTheme ? 1 : 0);
    st.step();
    user.setId(static_cast<int>(db_.lastInsertId()));
    return true;
}

bool TableUser::update(const User& user) {
    Statement st = db_.prepare(
        "UPDATE users SET login = ?, password_hash = ?, kind = ?, first_name = ?, last_name = ?,"
        " phone = ?, email = ?, license_number = ?, license_categories = ?, license_expiry = ?,"
        " balance = ?, language = ?, notifications = ?, dark_theme = ? WHERE id = ?");
    bindUser(st, user);
    const UserSettings& settings = user.settings();
    st.bindText(12, settings.language)
      .bindInt(13, settings.notifications ? 1 : 0)
      .bindInt(14, settings.darkTheme ? 1 : 0)
      .bindInt(15, user.getId());
    st.step();
    Statement ch = db_.prepare("SELECT changes()");
    ch.step();
    return ch.columnInt(0) > 0;
}

bool TableUser::remove(int id) {
    Statement st = db_.prepare("DELETE FROM users WHERE id = ?");
    st.bindInt(1, id);
    st.step();
    Statement ch = db_.prepare("SELECT changes()");
    ch.step();
    return ch.columnInt(0) > 0;
}

std::unique_ptr<User> TableUser::findByLogin(const std::string& login) {
    Statement st = db_.prepare(std::string("SELECT ") + kColumns + " FROM users WHERE login = ?");
    st.bindText(1, login);
    if (!st.step()) return nullptr;
    return fromRow(st);
}

std::unique_ptr<User> TableUser::findById(int id) {
    Statement st = db_.prepare(std::string("SELECT ") + kColumns + " FROM users WHERE id = ?");
    st.bindInt(1, id);
    if (!st.step()) return nullptr;
    return fromRow(st);
}

std::vector<std::unique_ptr<User>> TableUser::findAll() {
    std::vector<std::unique_ptr<User>> result;
    Statement st = db_.prepare(std::string("SELECT ") + kColumns + " FROM users ORDER BY id");
    while (st.step()) result.push_back(fromRow(st));
    return result;
}
