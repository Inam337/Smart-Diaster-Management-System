#pragma once
// Business logic. Services own the DSA structures and keep them in step with MySQL.
#include <array>
#include <ctime>
#include <optional>
#include <string>
#include <vector>

#include "../dao/Dao.h"
#include "../dsa/ActivityHistory.h"
#include "../dsa/EmergencyQueue.h"
#include "../dsa/IncidentList.h"
#include "../models/Models.h"

namespace svc {

inline std::string now(const char* fmt = "%Y-%m-%d %H:%M") {
    char buf[32];
    std::time_t t = std::time(nullptr);
    std::strftime(buf, sizeof buf, fmt, std::localtime(&t));
    return buf;
}

// ================================================================== activity log + Stack
class ActivityService {
    dao::ActivityDAO dao;
    dsa::ActivityHistory stack;

public:
    ActivityService() {
        auto recent = dao.recent(15);                                        // newest first
        for (size_t i = recent.size(); i-- > 0;) stack.addActivity(recent[i][0] + "  " + recent[i][1]);   // newest ends on TOP
    }
    void log(const std::string& description, int incidentId = 0) {
        dao.insert(description, incidentId);
        stack.addActivity(now("%d %b %H:%M") + "  " + description);         // Push
    }
    bool popLatest(std::string& out) { return stack.removeLatestActivity(out); }   // memory only
    const std::string* peekLatest() const { return stack.latest(); }
    std::vector<std::string> history() const { return stack.displayHistory(); }
    size_t size() const { return stack.size(); }
    std::vector<db::Row> databaseLog(int limit) { return dao.recent(limit); }
};

// ================================================================== incidents + LinkedList
class IncidentService {
    dao::IncidentDAO dao;
    dao::TeamDAO teamDao;
    dsa::IncidentList list;
    ActivityService& activity;

public:
    explicit IncidentService(ActivityService& a) : activity(a) {
        for (auto& i : dao.findAll()) list.addIncident(i);
    }

    Incident report(const std::string& type, const std::string& location, const std::string& severity, const std::string& desc) {
        Incident i;
        i.type = type; i.location = location; i.severity = severity; i.description = desc;
        int id = dao.insert(i);
        Incident saved = *dao.findById(id);
        list.addIncident(saved);                                             // linked-list insert
        activity.log("Incident #" + std::to_string(id) + " registered: " + type + " at " + location + " [" + severity + "]", id);
        return saved;
    }
    void update(const Incident& i) {
        dao.update(i);
        activity.log("Incident #" + std::to_string(i.id) + " updated (" + i.type + ", " + i.severity + ", " + i.status + ")", i.id);
    }
    void remove(int id) {
        teamDao.releaseByIncident(id);
        dao.remove(id);
        list.removeIncident(id);                                             // linked-list delete
        activity.log("Incident #" + std::to_string(id) + " deleted");
    }

    Incident* find(int id) { return list.searchById(id); }                  // linked-list search
    std::vector<Incident> search(const std::string& k) const { return list.search(k); }
    std::vector<Incident> all() const { return list.displayIncidents(); }   // linked-list traversal
    size_t count() const { return list.size(); }

    std::vector<Incident> open() const {
        std::vector<Incident> v;
        for (auto& i : list.displayIncidents()) if (i.status != "Completed") v.push_back(i);
        return v;
    }
    std::vector<Incident> completed() const {
        std::vector<Incident> v;
        for (auto& i : list.displayIncidents()) if (i.status == "Completed") v.push_back(i);
        return v;
    }
    void syncStatus(int id, const std::string& status) {                    // keep memory in step with DB
        if (Incident* i = list.searchById(id)) i->status = status;
    }
};

// ================================================================== emergency requests + Queue
class EmergencyService {
    dao::RequestDAO dao;
    dsa::EmergencyQueue queue;
    ActivityService& activity;

public:
    explicit EmergencyService(ActivityService& a) : activity(a) {
        for (auto& r : dao.findPending()) queue.addRequest(r);              // rebuild queue, oldest at FRONT
    }

    EmergencyRequest registerRequest(const std::string& name, const std::string& contact, const std::string& location, int incidentId) {
        EmergencyRequest r;
        r.victim = name; r.contact = contact; r.location = location; r.incidentId = incidentId; r.status = "Pending";
        r.id = dao.insert(r);
        r.createdAt = now();                                                // shown in the queue table
        queue.addRequest(r);                                                // Enqueue
        activity.log("Emergency request #" + std::to_string(r.id) + " received from " + name + " (" + location + ")", incidentId);
        return r;
    }

    // Dequeue the oldest pending request. False when the queue is empty.
    bool processNext(EmergencyRequest& out) {
        if (!queue.processRequest(out)) return false;
        dao.markProcessed(out.id);
        out.status = "Processed";
        activity.log("Emergency request #" + std::to_string(out.id) + " (" + out.victim + ") processed", out.incidentId);
        return true;
    }
    void linkIncident(EmergencyRequest& r, int incidentId) {
        dao.linkIncident(r.id, incidentId);
        r.incidentId = incidentId;
    }

    const EmergencyRequest* peek() const { return queue.peekNext(); }
    std::vector<EmergencyRequest> pending() const { return queue.displayRequests(); }
    size_t pendingCount() const { return queue.size(); }
    std::vector<EmergencyRequest> all() { return dao.findAll(); }
};

// ================================================================== rescue teams
class TeamService {
    dao::TeamDAO dao;
    ActivityService& activity;
    IncidentService& incidents;

public:
    TeamService(ActivityService& a, IncidentService& i) : activity(a), incidents(i) {}

    RescueTeam add(const std::string& name, const std::string& contact) {
        RescueTeam t;
        t.name = name; t.contact = contact; t.availability = "Available";
        t.id = dao.insert(t);
        activity.log("Rescue team added: " + name);
        return t;
    }
    std::vector<RescueTeam> all() { return dao.findAll(); }
    std::vector<RescueTeam> available() { return dao.findAvailable(); }
    std::optional<RescueTeam> find(int id) { return dao.findById(id); }

    // manual change only Available <-> Off Duty (Busy is controlled by assignments)
    void setAvailability(RescueTeam& t, const std::string& status) {
        dao.updateAvailability(t.id, status);
        t.availability = status;
        activity.log("Team " + t.name + " status changed to " + status);
    }
    void remove(const RescueTeam& t) {
        dao.remove(t.id);
        activity.log("Rescue team removed: " + t.name);
    }
    void assign(Incident& incident, RescueTeam& team) {
        dao.assign(incident.id, team.id);
        team.availability = "Busy";
        if (incident.status == "Reported") incidents.syncStatus(incident.id, "In Progress");
        activity.log("Rescue team " + team.name + " assigned to Incident #" + std::to_string(incident.id), incident.id);
    }
    int completeOperation(Incident& incident) {
        int released = dao.completeOperation(incident.id);
        incidents.syncStatus(incident.id, "Completed");
        activity.log("Operation completed for Incident #" + std::to_string(incident.id), incident.id);
        return released;
    }
    std::vector<db::Row> assignments() { return dao.findAssignments(); }
};

// ================================================================== resources
class ResourceService {
    dao::ResourceDAO dao;
    ActivityService& activity;

public:
    static constexpr int LOW_STOCK = 20;
    explicit ResourceService(ActivityService& a) : activity(a) {}

    Resource add(const std::string& name, const std::string& category, int qty, const std::string& unit) {
        Resource r;
        r.name = name; r.category = category; r.quantity = qty; r.unit = unit;
        r.id = dao.insert(r);
        activity.log("Resource added: " + name + " x" + std::to_string(qty) + " " + unit);
        return r;
    }
    std::vector<Resource> all() { return dao.findAll(); }
    std::optional<Resource> find(int id) { return dao.findById(id); }
    void restock(const Resource& r, int qty) {
        dao.restock(r.id, qty);
        activity.log("Restocked " + r.name + " +" + std::to_string(qty) + " " + r.unit);
    }
    void remove(const Resource& r) {
        dao.remove(r.id);
        activity.log("Resource removed: " + r.name);
    }
    bool allocate(const Resource& r, const Incident& incident, int qty) {
        if (!dao.allocate(r.id, incident.id, qty)) return false;
        activity.log("Allocated " + std::to_string(qty) + " " + r.unit + " of " + r.name + " to Incident #" +
                         std::to_string(incident.id), incident.id);
        return true;
    }
    std::vector<db::Row> allocations() { return dao.findAllocations(); }
};

// ================================================================== dashboard / reports
class ReportService {
    dao::ReportDAO dao;

public:
    int totalIncidents() { return dao.scalar("SELECT COUNT(*) FROM incidents"); }
    int pendingRequests() { return dao.scalar("SELECT COUNT(*) FROM emergency_requests WHERE status='Pending'"); }
    int availableTeams() { return dao.scalar("SELECT COUNT(*) FROM rescue_teams WHERE availability='Available'"); }
    int completedOperations() { return dao.scalar("SELECT COUNT(*) FROM incidents WHERE status='Completed'"); }
    int activeIncidents() { return dao.scalar("SELECT COUNT(*) FROM incidents WHERE status<>'Completed'"); }
    int criticalOpen() { return dao.scalar("SELECT COUNT(*) FROM incidents WHERE severity='Critical' AND status<>'Completed'"); }
    int totalTeams() { return dao.scalar("SELECT COUNT(*) FROM rescue_teams"); }
    int lowStockItems() {
        return dao.scalar("SELECT COUNT(*) FROM resources WHERE quantity<" + std::to_string(ResourceService::LOW_STOCK));
    }
    std::vector<std::pair<std::string, std::array<int, 3>>> byDisaster() {
        return dao.grouped("disaster_type", {"Flood", "Fire", "Earthquake", "Accident"});
    }
    std::vector<std::pair<std::string, std::array<int, 3>>> bySeverity() {
        return dao.grouped("severity", {"Low", "Medium", "High", "Critical"});
    }
};

}  // namespace svc
