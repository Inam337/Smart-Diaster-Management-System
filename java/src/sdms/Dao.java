package sdms;

import java.util.ArrayList;
import java.util.List;

// Data-access layer: every SQL statement of the application lives here.
final class Dao {
    private Dao() {}

    static int num(String s) {
        try { return Integer.parseInt(s.trim()); } catch (NumberFormatException e) { return 0; }
    }
    static Object idOrNull(int id) { return id > 0 ? (Object) id : null; }

    // ================================================================== incidents
    static class IncidentDAO {
        static final String COLS = "incident_id, disaster_type, location, severity, COALESCE(description,''), status, "
                + "DATE_FORMAT(reported_at,'%Y-%m-%d %H:%i')";

        static Incident map(String[] r) { return new Incident(num(r[0]), r[1], r[2], r[3], r[4], r[5], r[6]); }

        int insert(Incident i) {
            return Db.insert("INSERT INTO incidents (disaster_type, location, severity, description) VALUES (?,?,?,?)",
                    i.type, i.location, i.severity, i.description);
        }
        void update(Incident i) {
            Db.exec("UPDATE incidents SET disaster_type=?, location=?, severity=?, description=?, status=? WHERE incident_id=?",
                    i.type, i.location, i.severity, i.description, i.status, i.id);
        }
        void remove(int id) { Db.exec("DELETE FROM incidents WHERE incident_id=?", id); }

        Incident findById(int id) {
            List<String[]> rows = Db.query("SELECT " + COLS + " FROM incidents WHERE incident_id=?", id);
            return rows.isEmpty() ? null : map(rows.get(0));
        }
        List<Incident> findAll() {
            List<Incident> list = new ArrayList<>();
            for (String[] r : Db.query("SELECT " + COLS + " FROM incidents ORDER BY incident_id")) list.add(map(r));
            return list;
        }
    }

    // ================================================================== emergency requests
    static class RequestDAO {
        static final String COLS = "request_id, victim_name, contact, location, COALESCE(incident_id,0), status, "
                + "DATE_FORMAT(created_at,'%Y-%m-%d %H:%i')";

        static EmergencyRequest map(String[] r) {
            return new EmergencyRequest(num(r[0]), r[1], r[2], r[3], num(r[4]), r[5], r[6]);
        }

        int insert(EmergencyRequest r) {
            return Db.insert("INSERT INTO emergency_requests (victim_name, contact, location, incident_id) VALUES (?,?,?,?)",
                    r.victim, r.contact, r.location, idOrNull(r.incidentId));
        }
        void markProcessed(int id) {
            Db.exec("UPDATE emergency_requests SET status='Processed', processed_at=NOW() WHERE request_id=?", id);
        }
        void linkIncident(int requestId, int incidentId) {
            Db.exec("UPDATE emergency_requests SET incident_id=? WHERE request_id=?", incidentId, requestId);
        }
        // oldest first - used to rebuild the FIFO queue at startup
        List<EmergencyRequest> findPending() {
            return fetch("SELECT " + COLS + " FROM emergency_requests WHERE status='Pending' ORDER BY created_at, request_id");
        }
        List<EmergencyRequest> findAll() {
            return fetch("SELECT " + COLS + " FROM emergency_requests ORDER BY request_id DESC");
        }
        private List<EmergencyRequest> fetch(String sql) {
            List<EmergencyRequest> list = new ArrayList<>();
            for (String[] r : Db.query(sql)) list.add(map(r));
            return list;
        }
    }

    // ================================================================== rescue teams
    static class TeamDAO {
        static RescueTeam map(String[] r) { return new RescueTeam(num(r[0]), r[1], r[2], r[3]); }

        int insert(RescueTeam t) {
            return Db.insert("INSERT INTO rescue_teams (team_name, contact, availability) VALUES (?,?,?)", t.name, t.contact, t.availability);
        }
        List<RescueTeam> findAll() { return fetch("SELECT team_id, team_name, contact, availability FROM rescue_teams ORDER BY team_id"); }
        List<RescueTeam> findAvailable() {
            return fetch("SELECT team_id, team_name, contact, availability FROM rescue_teams WHERE availability='Available' ORDER BY team_id");
        }
        RescueTeam findById(int id) {
            List<RescueTeam> v = fetch("SELECT team_id, team_name, contact, availability FROM rescue_teams WHERE team_id=?", id);
            return v.isEmpty() ? null : v.get(0);
        }
        void updateAvailability(int id, String a) { Db.exec("UPDATE rescue_teams SET availability=? WHERE team_id=?", a, id); }
        void remove(int id) { Db.exec("DELETE FROM rescue_teams WHERE team_id=?", id); }

        // ONE transaction: team becomes Busy + assignment row + incident becomes In Progress
        void assign(int incidentId, int teamId) {
            try (Db.Tx tx = new Db.Tx()) {
                if (Db.exec("UPDATE rescue_teams SET availability='Busy' WHERE team_id=? AND availability='Available'", teamId) != 1)
                    throw new Db.DbError("Team is not available any more.");
                Db.exec("INSERT INTO team_assignments (incident_id, team_id) VALUES (?,?)", incidentId, teamId);
                Db.exec("UPDATE incidents SET status='In Progress' WHERE incident_id=? AND status='Reported'", incidentId);
                tx.commit();
            }
        }

        // ONE transaction: assignments Completed, teams Available, incident Completed. Returns teams released.
        int completeOperation(int incidentId) {
            try (Db.Tx tx = new Db.Tx()) {
                int released = releaseTeams(incidentId);
                Db.exec("UPDATE incidents SET status='Completed' WHERE incident_id=?", incidentId);
                tx.commit();
                return released;
            }
        }

        // frees teams working on an incident (used before that incident is deleted)
        void releaseByIncident(int incidentId) {
            try (Db.Tx tx = new Db.Tx()) {
                releaseTeams(incidentId);
                tx.commit();
            }
        }

        // Rows: assignment id, incident id, type, location, team, assigned at, status
        List<String[]> findAssignments() {
            return Db.query("SELECT a.assignment_id, a.incident_id, i.disaster_type, i.location, t.team_name, "
                    + "DATE_FORMAT(a.assigned_at,'%Y-%m-%d %H:%i'), a.status "
                    + "FROM team_assignments a JOIN incidents i ON i.incident_id=a.incident_id "
                    + "JOIN rescue_teams t ON t.team_id=a.team_id ORDER BY a.assignment_id DESC");
        }

        private int releaseTeams(int incidentId) {
            int n = Db.exec("UPDATE rescue_teams t JOIN team_assignments a ON a.team_id=t.team_id "
                    + "SET t.availability='Available' WHERE a.incident_id=? AND a.status='Active' AND t.availability='Busy'", incidentId);
            Db.exec("UPDATE team_assignments SET status='Completed', completed_at=NOW() WHERE incident_id=? AND status='Active'", incidentId);
            return n;
        }
        private List<RescueTeam> fetch(String sql, Object... params) {
            List<RescueTeam> list = new ArrayList<>();
            for (String[] r : Db.query(sql, params)) list.add(map(r));
            return list;
        }
    }

    // ================================================================== resources
    static class ResourceDAO {
        static final String SELECT = "SELECT resource_id, resource_name, category, quantity, unit FROM resources ";

        static Resource map(String[] r) { return new Resource(num(r[0]), r[1], r[2], num(r[3]), r[4]); }

        int insert(Resource r) {
            return Db.insert("INSERT INTO resources (resource_name, category, quantity, unit) VALUES (?,?,?,?)",
                    r.name, r.category, r.quantity, r.unit);
        }
        List<Resource> findAll() {
            List<Resource> list = new ArrayList<>();
            for (String[] r : Db.query(SELECT + "ORDER BY category, resource_name")) list.add(map(r));
            return list;
        }
        Resource findById(int id) {
            List<String[]> rows = Db.query(SELECT + "WHERE resource_id=?", id);
            return rows.isEmpty() ? null : map(rows.get(0));
        }
        void restock(int id, int qty) { Db.exec("UPDATE resources SET quantity=quantity+? WHERE resource_id=?", qty, id); }
        void remove(int id) { Db.exec("DELETE FROM resources WHERE resource_id=?", id); }

        // ONE transaction: reduce stock (never below 0) + record the allocation. False if not enough stock.
        boolean allocate(int resourceId, int incidentId, int qty) {
            try (Db.Tx tx = new Db.Tx()) {
                if (Db.exec("UPDATE resources SET quantity=quantity-? WHERE resource_id=? AND quantity>=?", qty, resourceId, qty) != 1)
                    return false;                                  // Tx rolls back
                Db.exec("INSERT INTO resource_allocations (resource_id, incident_id, quantity) VALUES (?,?,?)", resourceId, incidentId, qty);
                tx.commit();
                return true;
            }
        }

        // Rows: allocation id, resource, qty, unit, incident id, type, date
        List<String[]> findAllocations() {
            return Db.query("SELECT a.allocation_id, r.resource_name, a.quantity, r.unit, a.incident_id, i.disaster_type, "
                    + "DATE_FORMAT(a.allocated_at,'%Y-%m-%d %H:%i') "
                    + "FROM resource_allocations a JOIN resources r ON r.resource_id=a.resource_id "
                    + "JOIN incidents i ON i.incident_id=a.incident_id ORDER BY a.allocation_id DESC");
        }
    }

    // ================================================================== activity history
    static class ActivityDAO {
        void insert(String description, int incidentId) {
            Db.exec("INSERT INTO activity_history (activity_description, incident_id) VALUES (?,?)", description, idOrNull(incidentId));
        }
        // newest first; rows: time text, description
        List<String[]> recent(int limit) {
            return Db.query("SELECT DATE_FORMAT(activity_date,'%d %b %H:%i'), activity_description "
                    + "FROM activity_history ORDER BY activity_id DESC LIMIT " + limit);
        }
    }

    // ================================================================== reports
    static class Group {
        final String key;
        int total, completed, active;
        Group(String k) { key = k; }
    }

    static class ReportDAO {
        int scalar(String sql) {
            List<String[]> rows = Db.query(sql);
            return rows.isEmpty() ? 0 : num(rows.get(0)[0]);
        }
        // one row per key (keys come from the ENUM values so zero rows still appear)
        List<Group> grouped(String column, String[] keys) {
            List<Group> out = new ArrayList<>();
            for (String k : keys) out.add(new Group(k));
            for (String[] r : Db.query("SELECT " + column + ", COUNT(*), SUM(status='Completed'), SUM(status<>'Completed') "
                    + "FROM incidents GROUP BY " + column)) {
                for (Group g : out)
                    if (g.key.equals(r[0])) { g.total = num(r[1]); g.completed = num(r[2]); g.active = num(r[3]); }
            }
            return out;
        }
    }
}
