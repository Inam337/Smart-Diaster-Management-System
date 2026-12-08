#pragma once
// Data-access layer: every SQL statement of the application lives here.
#include <array>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../config/Database.h"
#include "../models/Models.h"

namespace dao {

using db::conn;
using db::Row;
using db::Tx;

inline int num(const std::string& s) { return std::atoi(s.c_str()); }
inline std::string q(const std::string& s) { return conn().q(s); }
inline std::string idOrNull(int id) { return id > 0 ? std::to_string(id) : "NULL"; }

// ================================================================== incidents
struct IncidentDAO {
    static constexpr const char* COLS =
        "incident_id, disaster_type, location, severity, COALESCE(description,''), status, "
        "DATE_FORMAT(reported_at,'%Y-%m-%d %H:%i')";

    static Incident map(const Row& r) { return Incident{num(r[0]), r[1], r[2], r[3], r[4], r[5], r[6]}; }

    int insert(const Incident& i) {
        conn().exec("INSERT INTO incidents (disaster_type, location, severity, description) VALUES (" +
                    q(i.type) + "," + q(i.location) + "," + q(i.severity) + "," + q(i.description) + ")");
        return (int)conn().insertId();
    }
    void update(const Incident& i) {
        conn().exec("UPDATE incidents SET disaster_type=" + q(i.type) + ", location=" + q(i.location) +
                    ", severity=" + q(i.severity) + ", description=" + q(i.description) +
                    ", status=" + q(i.status) + " WHERE incident_id=" + std::to_string(i.id));
    }
    void remove(int id) { conn().exec("DELETE FROM incidents WHERE incident_id=" + std::to_string(id)); }

    std::optional<Incident> findById(int id) {
        auto rows = conn().query(std::string("SELECT ") + COLS + " FROM incidents WHERE incident_id=" + std::to_string(id));
        if (rows.empty()) return std::nullopt;
        return map(rows[0]);
    }
    std::vector<Incident> findAll() {
        std::vector<Incident> list;
        for (auto& r : conn().query(std::string("SELECT ") + COLS + " FROM incidents ORDER BY incident_id")) list.push_back(map(r));
        return list;
    }
};

// ================================================================== emergency requests
struct RequestDAO {
    static constexpr const char* COLS =
        "request_id, victim_name, contact, location, COALESCE(incident_id,0), status, "
        "DATE_FORMAT(created_at,'%Y-%m-%d %H:%i')";

    static EmergencyRequest map(const Row& r) {
        return EmergencyRequest{num(r[0]), r[1], r[2], r[3], num(r[4]), r[5], r[6]};
    }

    int insert(const EmergencyRequest& r) {
        conn().exec("INSERT INTO emergency_requests (victim_name, contact, location, incident_id) VALUES (" +
                    q(r.victim) + "," + q(r.contact) + "," + q(r.location) + "," + idOrNull(r.incidentId) + ")");
        return (int)conn().insertId();
    }
    void markProcessed(int id) {
        conn().exec("UPDATE emergency_requests SET status='Processed', processed_at=NOW() WHERE request_id=" + std::to_string(id));
    }
    void linkIncident(int requestId, int incidentId) {
        conn().exec("UPDATE emergency_requests SET incident_id=" + std::to_string(incidentId) +
                    " WHERE request_id=" + std::to_string(requestId));
    }
    // oldest first - used to rebuild the FIFO queue at startup
    std::vector<EmergencyRequest> findPending() {
        return fetch("SELECT " + std::string(COLS) + " FROM emergency_requests WHERE status='Pending' ORDER BY created_at, request_id");
    }
    std::vector<EmergencyRequest> findAll() {
        return fetch("SELECT " + std::string(COLS) + " FROM emergency_requests ORDER BY request_id DESC");
    }

private:
    std::vector<EmergencyRequest> fetch(const std::string& sql) {
        std::vector<EmergencyRequest> list;
        for (auto& r : conn().query(sql)) list.push_back(map(r));
        return list;
    }
};

// ================================================================== rescue teams
struct TeamDAO {
    static RescueTeam map(const Row& r) { return RescueTeam{num(r[0]), r[1], r[2], r[3]}; }

    int insert(const RescueTeam& t) {
        conn().exec("INSERT INTO rescue_teams (team_name, contact, availability) VALUES (" +
                    q(t.name) + "," + q(t.contact) + "," + q(t.availability) + ")");
        return (int)conn().insertId();
    }
    std::vector<RescueTeam> findAll() { return fetch("SELECT team_id, team_name, contact, availability FROM rescue_teams ORDER BY team_id"); }
    std::vector<RescueTeam> findAvailable() {
        return fetch("SELECT team_id, team_name, contact, availability FROM rescue_teams WHERE availability='Available' ORDER BY team_id");
    }
    std::optional<RescueTeam> findById(int id) {
        auto v = fetch("SELECT team_id, team_name, contact, availability FROM rescue_teams WHERE team_id=" + std::to_string(id));
        if (v.empty()) return std::nullopt;
        return v[0];
    }
    void updateAvailability(int id, const std::string& a) {
        conn().exec("UPDATE rescue_teams SET availability=" + q(a) + " WHERE team_id=" + std::to_string(id));
    }
    void remove(int id) { conn().exec("DELETE FROM rescue_teams WHERE team_id=" + std::to_string(id)); }

    // ONE transaction: team becomes Busy + assignment row + incident becomes In Progress
    void assign(int incidentId, int teamId) {
        Tx tx;
        conn().exec("UPDATE rescue_teams SET availability='Busy' WHERE team_id=" + std::to_string(teamId) +
                    " AND availability='Available'");
        if (conn().affected() != 1) throw db::DbError("Team is not available any more.");
        conn().exec("INSERT INTO team_assignments (incident_id, team_id) VALUES (" + std::to_string(incidentId) + "," +
                    std::to_string(teamId) + ")");
        conn().exec("UPDATE incidents SET status='In Progress' WHERE incident_id=" + std::to_string(incidentId) +
                    " AND status='Reported'");
        tx.commit();
    }

    // ONE transaction: assignments Completed, teams Available, incident Completed. Returns teams released.
    int completeOperation(int incidentId) {
        Tx tx;
        int released = releaseTeams(incidentId);
        conn().exec("UPDATE incidents SET status='Completed' WHERE incident_id=" + std::to_string(incidentId));
        tx.commit();
        return released;
    }

    // frees teams working on an incident (used before that incident is deleted)
    void releaseByIncident(int incidentId) {
        Tx tx;
        releaseTeams(incidentId);
        tx.commit();
    }

    // Rows: assignment id, incident id, type, location, team, assigned at, status
    std::vector<Row> findAssignments() {
        return conn().query(
            "SELECT a.assignment_id, a.incident_id, i.disaster_type, i.location, t.team_name, "
            "DATE_FORMAT(a.assigned_at,'%Y-%m-%d %H:%i'), a.status "
            "FROM team_assignments a JOIN incidents i ON i.incident_id=a.incident_id "
            "JOIN rescue_teams t ON t.team_id=a.team_id ORDER BY a.assignment_id DESC");
    }

private:
    int releaseTeams(int incidentId) {
        std::string id = std::to_string(incidentId);
        conn().exec("UPDATE rescue_teams t JOIN team_assignments a ON a.team_id=t.team_id "
                    "SET t.availability='Available' WHERE a.incident_id=" + id +
                    " AND a.status='Active' AND t.availability='Busy'");
        int n = (int)conn().affected();
        conn().exec("UPDATE team_assignments SET status='Completed', completed_at=NOW() WHERE incident_id=" + id +
                    " AND status='Active'");
        return n;
    }
    std::vector<RescueTeam> fetch(const std::string& sql) {
        std::vector<RescueTeam> list;
        for (auto& r : conn().query(sql)) list.push_back(map(r));
        return list;
    }
};

// ================================================================== resources
struct ResourceDAO {
    static Resource map(const Row& r) { return Resource{num(r[0]), r[1], r[2], num(r[3]), r[4]}; }

    int insert(const Resource& r) {
        conn().exec("INSERT INTO resources (resource_name, category, quantity, unit) VALUES (" + q(r.name) + "," +
                    q(r.category) + "," + std::to_string(r.quantity) + "," + q(r.unit) + ")");
        return (int)conn().insertId();
    }
    std::vector<Resource> findAll() {
        std::vector<Resource> list;
        for (auto& r : conn().query("SELECT resource_id, resource_name, category, quantity, unit FROM resources ORDER BY category, resource_name"))
            list.push_back(map(r));
        return list;
    }
    std::optional<Resource> findById(int id) {
        auto rows = conn().query("SELECT resource_id, resource_name, category, quantity, unit FROM resources WHERE resource_id=" + std::to_string(id));
        if (rows.empty()) return std::nullopt;
        return map(rows[0]);
    }
    void restock(int id, int qty) {
        conn().exec("UPDATE resources SET quantity=quantity+" + std::to_string(qty) + " WHERE resource_id=" + std::to_string(id));
    }
    void remove(int id) { conn().exec("DELETE FROM resources WHERE resource_id=" + std::to_string(id)); }

    // ONE transaction: reduce stock (never below 0) + record the allocation. False if not enough stock.
    bool allocate(int resourceId, int incidentId, int qty) {
        Tx tx;
        conn().exec("UPDATE resources SET quantity=quantity-" + std::to_string(qty) + " WHERE resource_id=" +
                    std::to_string(resourceId) + " AND quantity>=" + std::to_string(qty));
        if (conn().affected() != 1) return false;            // Tx rolls back
        conn().exec("INSERT INTO resource_allocations (resource_id, incident_id, quantity) VALUES (" +
                    std::to_string(resourceId) + "," + std::to_string(incidentId) + "," + std::to_string(qty) + ")");
        tx.commit();
        return true;
    }

    // Rows: allocation id, resource, qty, unit, incident id, type, date
    std::vector<Row> findAllocations() {
        return conn().query(
            "SELECT a.allocation_id, r.resource_name, a.quantity, r.unit, a.incident_id, i.disaster_type, "
            "DATE_FORMAT(a.allocated_at,'%Y-%m-%d %H:%i') "
            "FROM resource_allocations a JOIN resources r ON r.resource_id=a.resource_id "
            "JOIN incidents i ON i.incident_id=a.incident_id ORDER BY a.allocation_id DESC");
    }
};

// ================================================================== activity history
struct ActivityDAO {
    void insert(const std::string& description, int incidentId) {
        conn().exec("INSERT INTO activity_history (activity_description, incident_id) VALUES (" + q(description) + "," +
                    idOrNull(incidentId) + ")");
    }
    // newest first; rows: time text, description
    std::vector<Row> recent(int limit) {
        return conn().query("SELECT DATE_FORMAT(activity_date,'%d %b %H:%i'), activity_description "
                            "FROM activity_history ORDER BY activity_id DESC LIMIT " + std::to_string(limit));
    }
};

// ================================================================== reports
struct ReportDAO {
    int scalar(const std::string& sql) {
        auto rows = conn().query(sql);
        return rows.empty() ? 0 : num(rows[0][0]);
    }
    // key -> {total, completed, active}; keys come from the given ENUM values so zero rows still appear
    std::vector<std::pair<std::string, std::array<int, 3>>> grouped(const std::string& column, const std::vector<std::string>& keys) {
        std::vector<std::pair<std::string, std::array<int, 3>>> out;
        for (auto& k : keys) out.push_back({k, {0, 0, 0}});
        for (auto& r : conn().query("SELECT " + column + ", COUNT(*), SUM(status='Completed'), SUM(status<>'Completed') "
                                    "FROM incidents GROUP BY " + column)) {
            for (auto& e : out)
                if (e.first == r[0]) e.second = {num(r[1]), num(r[2]), num(r[3])};
        }
        return out;
    }
};

}  // namespace dao
