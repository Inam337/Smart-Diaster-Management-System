package sdms;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.sql.*;
import java.util.ArrayList;
import java.util.List;

// MySQL access through JDBC (MySQL Connector/J). All values are bound with PreparedStatement.
final class Db {
    private Db() {}

    static final String DB_NAME = "disaster_management";

    static class DbError extends RuntimeException {
        DbError(String m) { super(m); }
    }

    // ------------------------------------------------------------------ settings (db.properties)
    static class Settings {
        String host = "localhost", user = "root", password = "";
        int port = 3306;

        void load() {
            java.util.Properties p = new java.util.Properties();
            try (InputStream in = new FileInputStream("db.properties")) {
                p.load(in);
            } catch (IOException e) { return; }
            host = p.getProperty("db.host", host);
            user = p.getProperty("db.user", user);
            password = p.getProperty("db.password", password);
            try { port = Integer.parseInt(p.getProperty("db.port", String.valueOf(port)).trim()); } catch (NumberFormatException ignored) {}
        }

        void save() {
            try (PrintWriter out = new PrintWriter(new OutputStreamWriter(new FileOutputStream("db.properties"), StandardCharsets.UTF_8))) {
                out.print("# SDMS MySQL connection settings\n"
                        + "db.host=" + host + "\ndb.port=" + port + "\ndb.user=" + user + "\ndb.password=" + password + "\n");
            } catch (IOException ignored) {}
        }

        String describe() { return user + "@" + host + ":" + port; }
    }

    // ------------------------------------------------------------------ connection
    private static Connection c;

    static void open(Settings s, boolean selectDatabase) {
        close();
        String url = "jdbc:mysql://" + s.host + ":" + s.port + "/" + (selectDatabase ? DB_NAME : "")
                + "?useUnicode=true&characterEncoding=UTF-8&connectionCollation=utf8mb4_general_ci"
                + "&useSSL=false&allowPublicKeyRetrieval=true&useAffectedRows=true&connectTimeout=5000";
        try {
            c = DriverManager.getConnection(url, s.user, s.password);
        } catch (SQLException e) {
            c = null;
            throw new DbError(e.getMessage());
        }
    }

    static void close() {
        if (c != null) { try { c.close(); } catch (SQLException ignored) {} c = null; }
    }

    private static PreparedStatement prepare(String sql, Object[] params, boolean keys) throws SQLException {
        if (c == null) throw new DbError("Not connected to MySQL.");
        PreparedStatement ps = keys ? c.prepareStatement(sql, Statement.RETURN_GENERATED_KEYS) : c.prepareStatement(sql);
        for (int i = 0; i < params.length; i++) ps.setObject(i + 1, params[i]);
        return ps;
    }

    // INSERT / UPDATE / DELETE - returns the number of affected rows
    static int exec(String sql, Object... params) {
        try (PreparedStatement ps = prepare(sql, params, false)) {
            return ps.executeUpdate();
        } catch (SQLException e) { throw new DbError(e.getMessage()); }
    }

    // INSERT - returns the generated AUTO_INCREMENT id
    static int insert(String sql, Object... params) {
        try (PreparedStatement ps = prepare(sql, params, true)) {
            ps.executeUpdate();
            try (ResultSet rs = ps.getGeneratedKeys()) { return rs.next() ? rs.getInt(1) : 0; }
        } catch (SQLException e) { throw new DbError(e.getMessage()); }
    }

    // SELECT - every column as text (NULL becomes "")
    static List<String[]> query(String sql, Object... params) {
        List<String[]> rows = new ArrayList<>();
        try (PreparedStatement ps = prepare(sql, params, false); ResultSet rs = ps.executeQuery()) {
            int n = rs.getMetaData().getColumnCount();
            while (rs.next()) {
                String[] row = new String[n];
                for (int i = 0; i < n; i++) { String v = rs.getString(i + 1); row[i] = v == null ? "" : v; }
                rows.add(row);
            }
        } catch (SQLException e) { throw new DbError(e.getMessage()); }
        return rows;
    }

    // Transaction: rolls back automatically unless commit() was called.  Use with try-with-resources.
    static final class Tx implements AutoCloseable {
        private boolean done;
        Tx() {
            try { c.setAutoCommit(false); } catch (SQLException e) { throw new DbError(e.getMessage()); }
        }
        void commit() {
            try { c.commit(); done = true; } catch (SQLException e) { throw new DbError(e.getMessage()); }
        }
        @Override public void close() {
            try {
                if (!done) c.rollback();
                c.setAutoCommit(true);
            } catch (SQLException ignored) {}
        }
    }

    // ------------------------------------------------------------------ first-time setup
    private static void runScript(String file) {
        String text;
        try {
            text = new String(Files.readAllBytes(Paths.get(file)), StandardCharsets.UTF_8);
        } catch (IOException e) {
            throw new DbError("Cannot read " + file + " (run the program from the project folder).");
        }
        StringBuilder clean = new StringBuilder();
        for (String line : text.split("\n", -1)) {
            if (line.trim().startsWith("--")) continue;                      // comment line
            clean.append(line).append('\n');
        }
        for (String stmt : clean.toString().split(";")) {
            if (stmt.trim().isEmpty()) continue;
            exec(stmt);
        }
    }

    // Creates the database/schema (and sample data when brand new) and seeds the default admin.
    // Returns true when a new database was created.
    static boolean ensureDatabase(Settings s) {
        open(s, false);
        boolean fresh = query("SHOW DATABASES LIKE '" + DB_NAME + "'").isEmpty();
        runScript("database/disaster_management.sql");           // idempotent (IF NOT EXISTS)
        if (fresh) runScript("database/sample_data.sql");
        open(s, true);
        if (query("SELECT COUNT(*) FROM admins").get(0)[0].equals("0")) {
            exec("INSERT INTO admins (username, password_hash, full_name) "
                    + "VALUES ('admin', SHA2('admin123', 256), 'System Administrator')");
        }
        return fresh;
    }
}
