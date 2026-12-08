#pragma once
// MySQL access through the official C client library (libmysql).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <mysql.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace db {

using Row = std::vector<std::string>;

struct DbError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

constexpr const char* DB_NAME = "disaster_management";

// ------------------------------------------------------------------ settings (db.properties)
struct Settings {
    std::string host = "localhost";
    std::string user = "root";
    std::string password;
    unsigned port = 3306;

    void load() {
        std::ifstream in("db.properties");
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            auto eq = line.find('=');
            if (eq == std::string::npos || line[0] == '#') continue;
            std::string k = line.substr(0, eq), v = line.substr(eq + 1);
            if (k == "db.host") host = v;
            else if (k == "db.user") user = v;
            else if (k == "db.password") password = v;
            else if (k == "db.port") port = (unsigned)std::atoi(v.c_str());
        }
    }
    void save() const {
        std::ofstream out("db.properties");
        out << "# SDMS MySQL connection settings\n"
            << "db.host=" << host << "\ndb.port=" << port << "\ndb.user=" << user << "\ndb.password=" << password << "\n";
    }
    std::string describe() const { return user + "@" + host + ":" + std::to_string(port); }
};

// ------------------------------------------------------------------ connection
class Connection {
    MYSQL* c = nullptr;

public:
    Connection() = default;
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    ~Connection() { close(); }

    void open(const Settings& s, bool selectDatabase) {
        close();
        c = mysql_init(nullptr);
        unsigned timeout = 5;
        mysql_options(c, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
        mysql_options(c, MYSQL_SET_CHARSET_NAME, "utf8mb4");
        if (!mysql_real_connect(c, s.host.c_str(), s.user.c_str(), s.password.c_str(),
                                selectDatabase ? DB_NAME : nullptr, s.port, nullptr, 0)) {
            std::string e = mysql_error(c);
            close();
            throw DbError(e);
        }
    }
    void close() { if (c) { mysql_close(c); c = nullptr; } }

    std::string esc(const std::string& s) {
        std::string out(s.size() * 2 + 1, '\0');
        unsigned long n = mysql_real_escape_string(c, &out[0], s.data(), (unsigned long)s.size());
        out.resize(n);
        return out;
    }
    std::string q(const std::string& s) { return "'" + esc(s) + "'"; }      // quoted + escaped literal

    void exec(const std::string& sql) {
        if (!c) throw DbError("Not connected to MySQL.");
        if (mysql_real_query(c, sql.c_str(), (unsigned long)sql.size())) throw DbError(mysql_error(c));
    }

    std::vector<Row> query(const std::string& sql) {
        exec(sql);
        std::vector<Row> rows;
        MYSQL_RES* res = mysql_store_result(c);
        if (!res) return rows;
        unsigned n = mysql_num_fields(res);
        while (MYSQL_ROW r = mysql_fetch_row(res)) {
            Row row;
            for (unsigned i = 0; i < n; ++i) row.push_back(r[i] ? r[i] : "");
            rows.push_back(std::move(row));
        }
        mysql_free_result(res);
        return rows;
    }

    long long insertId() { return (long long)mysql_insert_id(c); }
    long long affected() { return (long long)mysql_affected_rows(c); }
    void begin() { exec("START TRANSACTION"); }
    void commit() { exec("COMMIT"); }
    void rollback() { exec("ROLLBACK"); }
};

inline Connection& conn() {
    static Connection instance;
    return instance;
}

// RAII transaction: rolls back automatically unless commit() was called.
class Tx {
    bool done = false;

public:
    Tx() { conn().begin(); }
    void commit() { conn().commit(); done = true; }
    ~Tx() { if (!done) { try { conn().rollback(); } catch (...) {} } }
};

// ------------------------------------------------------------------ first-time setup
inline void runScript(const std::string& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw DbError("Cannot read " + file + " (run the program from the project folder).");
    std::stringstream clean;
    std::string line;
    while (std::getline(in, line)) {
        size_t p = line.find_first_not_of(" \t\r");
        if (p != std::string::npos && line.compare(p, 2, "--") == 0) continue;   // comment line
        clean << line << '\n';
    }
    std::string text = clean.str(), stmt;
    std::stringstream ss(text);
    while (std::getline(ss, stmt, ';')) {
        if (stmt.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        conn().exec(stmt);
    }
}

// Creates the database/schema (and sample data when brand new) and seeds the default admin.
// Returns true when a new database was created.
inline bool ensureDatabase(const Settings& s) {
    conn().open(s, false);
    bool fresh = conn().query(std::string("SHOW DATABASES LIKE '") + DB_NAME + "'").empty();
    runScript("database/disaster_management.sql");           // idempotent (IF NOT EXISTS)
    if (fresh) runScript("database/sample_data.sql");
    conn().open(s, true);
    if (conn().query("SELECT COUNT(*) FROM admins")[0][0] == "0") {
        conn().exec("INSERT INTO admins (username, password_hash, full_name) "
                    "VALUES ('admin', SHA2('admin123', 256), 'System Administrator')");
    }
    return fresh;
}

}  // namespace db
