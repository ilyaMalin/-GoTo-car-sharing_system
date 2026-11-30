#include "db/TableRental.hpp"

void TableRental::createTable() {
    db_.exec(
        "CREATE TABLE IF NOT EXISTS rentals ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,"
        " vehicle_id INTEGER NOT NULL,"
        " start_time INTEGER NOT NULL,"
        " end_time INTEGER NOT NULL DEFAULT 0,"
        " cost REAL NOT NULL DEFAULT 0)");
}

void TableRental::insert(int userId, const RentalRecord& r) {
    Statement st = db_.prepare(
        "INSERT INTO rentals (user_id, vehicle_id, start_time, end_time, cost) VALUES (?, ?, ?, ?, ?)");
    st.bindInt(1, userId)
      .bindInt(2, r.vehicleId)
      .bindInt64(3, static_cast<long long>(r.start))
      .bindInt64(4, static_cast<long long>(r.end))
      .bindDouble(5, r.cost);
    st.step();
}

bool TableRental::finishActive(int userId, std::time_t end, double cost) {
    Statement st = db_.prepare(
        "UPDATE rentals SET end_time = ?, cost = ? WHERE user_id = ? AND end_time = 0");
    st.bindInt64(1, static_cast<long long>(end)).bindDouble(2, cost).bindInt(3, userId);
    st.step();
    Statement ch = db_.prepare("SELECT changes()");
    ch.step();
    return ch.columnInt(0) > 0;
}

ActiveHistory TableRental::loadHistory(int userId) {
    ActiveHistory h;
    Statement st = db_.prepare(
        "SELECT vehicle_id, start_time, end_time, cost FROM rentals WHERE user_id = ? ORDER BY id");
    st.bindInt(1, userId);
    while (st.step()) {
        RentalRecord r;
        r.vehicleId = st.columnInt(0);
        r.start = static_cast<std::time_t>(st.columnInt64(1));
        r.end = static_cast<std::time_t>(st.columnInt64(2));
        r.cost = st.columnDouble(3);
        h.add(r);
    }
    return h;
}
