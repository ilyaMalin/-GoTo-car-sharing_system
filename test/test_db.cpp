#include "db/AuthService.hpp"
#include "user/Admin.hpp"
#include "user/PasswordHasher.hpp"
#include "user/VipUser.hpp"
#include <cassert>
#include <iostream>

int main() {
    Database db(":memory:");
    TableUser users(db);
    TableRental rentals(db);
    users.createTable();
    rentals.createTable();
    AuthService auth(users, rentals);

    assert(auth.registerUser("aleksey", "pass123") == AuthResult::Ok);
    assert(auth.registerUser("aleksey", "pass123") == AuthResult::LoginTaken);
    assert(auth.registerUser("ab", "pass123") == AuthResult::InvalidLogin);
    assert(auth.registerUser("newuser", "123") == AuthResult::WeakPassword);

    std::unique_ptr<User> u;
    assert(auth.login("nobody", "pass123", u) == AuthResult::UserNotFound);
    assert(auth.login("aleksey", "wrong1", u) == AuthResult::WrongPassword);
    assert(auth.login("aleksey", "pass123", u) == AuthResult::Ok);
    assert(u && u->getId() > 0 && u->getLogin() == "aleksey");

    u->profile().setName("Алексей", "Шевченко");
    u->profile().setPhone("+375291234567");
    u->license() = DriverLicense("AB123456", "B", 2035);
    u->wallet().topUp(100);
    u->settings().darkTheme = true;
    assert(users.update(*u));
    auto again = users.findById(u->getId());
    assert(again && again->profile().fullName() == "Алексей Шевченко");
    assert(again->profile().phone() == "+375291234567");
    assert(again->license().number() == "AB123456" && again->wallet().balance() == 100);
    assert(again->settings().darkTheme && again->checkPassword("pass123"));

    rentals.insert(u->getId(), RentalRecord{7, 1000, 0, 0});
    assert(rentals.finishActive(u->getId(), 4600, 12.5));
    assert(!rentals.finishActive(u->getId(), 5000, 1));
    std::unique_ptr<User> u2;
    assert(auth.login("aleksey", "pass123", u2) == AuthResult::Ok);
    assert(u2->history().records().size() == 1 && u2->history().totalSpent() == 12.5);

    Admin admin(0, "root", PasswordHasher::hash("admin123"));
    VipUser vip(0, "vipuser", PasswordHasher::hash("vip12345"));
    assert(users.insert(admin) && users.insert(vip));
    assert(!users.insert(admin));
    assert(users.findByLogin("root")->kind() == "admin");
    assert(users.findByLogin("vipuser")->rentalDiscount() == 0.15);
    assert(users.findAll().size() == 3);

    assert(users.remove(u->getId()));
    assert(!users.findById(u->getId()));
    assert(rentals.loadHistory(u->getId()).records().empty());
    assert(!users.remove(u->getId()));

    std::cout << AuthService::message(AuthResult::LoginTaken) << "\nDB ALL OK\n";
}
