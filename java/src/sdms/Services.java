package sdms;

import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

// Business logic. Services own the DSA structures and keep them in step with MySQL.
final class Services {
    private Services() {}

    static String now(String pattern) {
        return LocalDateTime.now().format(DateTimeFormatter.ofPattern(pattern, Locale.ENGLISH));
    }
    static String now() { return now("yyyy-MM-dd HH:mm"); }
}

// ================================================================== activity log + Stack
class ActivityService {
    private final Dao.ActivityDAO dao = new Dao.ActivityDAO();
    private final ActivityHistory stack = new ActivityHistory();

    ActivityService() {
        List<String[]> recent = dao.recent(15);                                   // newest first
        for (int i = recent.size() - 1; i >= 0; i--) stack.addActivity(recent.get(i)[0] + "  " + recent.get(i)[1]);   // newest ends on TOP
    }
    void log(String description) { log(description, 0); }
    void log(String description, int incidentId) {
        dao.insert(description, incidentId);
        stack.addActivity(Services.now("dd MMM HH:mm") + "  " + description);    // Push
    }
    String popLatest() { return stack.removeLatestActivity(); }                   // memory only
    String peekLatest() { return stack.latest(); }
    List<String> history() { return stack.displayHistory(); }
    int size() { return stack.size(); }
    List<String[]> databaseLog(int limit) { return dao.recent(limit); }
}

// ================================================================== incidents + LinkedList
class IncidentService {
    private final Dao.IncidentDAO dao = new Dao.IncidentDAO();
    private final Dao.TeamDAO teamDao = new Dao.TeamDAO();
    private final IncidentList list = new IncidentList();
    private final ActivityService activity;

    IncidentService(ActivityService a) {
        activity = a;
        for (Incident i : dao.findAll()) list.addIncident(i);
    }

    Incident report(String type, String location, String severity, String desc) {
        Incident i = new Incident();
        i.type = type; i.location = location; i.severity = severity; i.description = desc;
        int id = dao.insert(i);
        Incident saved = dao.findById(id);
        list.addIncident(saved);                                                  // linked-list insert
        activity.log("Incident #" + id + " registered: " + type + " at " + location + " [" + severity + "]", id);
        return saved;
    }
    void update(Incident i) {
        dao.update(i);
        activity.log("Incident #" + i.id + " updated (" + i.type + ", " + i.severity + ", " + i.status + ")", i.id);
    }
    void remove(int id) {
        teamDao.releaseByIncident(id);
        dao.remove(id);
        list.removeIncident(id);                                                  // linked-list delete
        activity.log("Incident #" + id + " deleted");
    }

    Incident find(int id) { return list.searchById(id); }                         // linked-list search
    List<Incident> search(String k) { return list.search(k); }
    List<Incident> all() { return list.displayIncidents(); }                      // linked-list traversal
    int count() { return list.size(); }

    List<Incident> open() {
        List<Incident> v = new ArrayList<>();
        for (Incident i : list.displayIncidents()) if (!i.status.equals("Completed")) v.add(i);
        return v;
    }
    List<Incident> completed() {
        List<Incident> v = new ArrayList<>();
        for (Incident i : list.displayIncidents()) if (i.status.equals("Completed")) v.add(i);
        return v;
    }
    void syncStatus(int id, String status) {                                      // keep memory in step with DB
        Incident i = list.searchById(id);
        if (i != null) i.status = status;
    }
}

// ================================================================== emergency requests + Queue
class EmergencyService {
    private final Dao.RequestDAO dao = new Dao.RequestDAO();
    private final EmergencyQueue queue = new EmergencyQueue();
    private final ActivityService activity;

    EmergencyService(ActivityService a) {
        activity = a;
        for (EmergencyRequest r : dao.findPending()) queue.addRequest(r);        // rebuild queue, oldest at FRONT
    }

    EmergencyRequest registerRequest(String name, String contact, String location, int incidentId) {
        EmergencyRequest r = new EmergencyRequest();
        r.victim = name; r.contact = contact; r.location = location; r.incidentId = incidentId; r.status = "Pending";
        r.id = dao.insert(r);
        r.createdAt = Services.now();                                             // shown in the queue table
        queue.addRequest(r);                                                      // Enqueue
        activity.log("Emergency request #" + r.id + " received from " + name + " (" + location + ")", incidentId);
        return r;
    }

    // Dequeue the oldest pending request. Null when the queue is empty.
    EmergencyRequest processNext() {
        EmergencyRequest r = queue.processRequest();
        if (r == null) return null;
        dao.markProcessed(r.id);
        r.status = "Processed";
        activity.log("Emergency request #" + r.id + " (" + r.victim + ") processed", r.incidentId);
        return r;
    }
    void linkIncident(EmergencyRequest r, int incidentId) {
        dao.linkIncident(r.id, incidentId);
        r.incidentId = incidentId;
    }

    EmergencyRequest peek() { return queue.peekNext(); }
    List<EmergencyRequest> pending() { return queue.displayRequests(); }
    int pendingCount() { return queue.size(); }
    List<EmergencyRequest> all() { return dao.findAll(); }
}

// ================================================================== rescue teams
class TeamService {
    private final Dao.TeamDAO dao = new Dao.TeamDAO();
    private final ActivityService activity;
    private final IncidentService incidents;

    TeamService(ActivityService a, IncidentService i) { activity = a; incidents = i; }

    RescueTeam add(String name, String contact) {
        RescueTeam t = new RescueTeam();
        t.name = name; t.contact = contact; t.availability = "Available";
        t.id = dao.insert(t);
        activity.log("Rescue team added: " + name);
        return t;
    }
    List<RescueTeam> all() { return dao.findAll(); }
    List<RescueTeam> available() { return dao.findAvailable(); }
    RescueTeam find(int id) { return dao.findById(id); }

    // manual change only Available <-> Off Duty (Busy is controlled by assignments)
    void setAvailability(RescueTeam t, String status) {
        dao.updateAvailability(t.id, status);
        t.availability = status;
        activity.log("Team " + t.name + " status changed to " + status);
    }
    void remove(RescueTeam t) {
        dao.remove(t.id);
        activity.log("Rescue team removed: " + t.name);
    }
    void assign(Incident incident, RescueTeam team) {
        dao.assign(incident.id, team.id);
        team.availability = "Busy";
        if (incident.status.equals("Reported")) incidents.syncStatus(incident.id, "In Progress");
        activity.log("Rescue team " + team.name + " assigned to Incident #" + incident.id, incident.id);
    }
    int completeOperation(Incident incident) {
        int released = dao.completeOperation(incident.id);
        incidents.syncStatus(incident.id, "Completed");
        activity.log("Operation completed for Incident #" + incident.id, incident.id);
        return released;
    }
    List<String[]> assignments() { return dao.findAssignments(); }
}

// ================================================================== resources
class ResourceService {
    static final int LOW_STOCK = 20;
    private final Dao.ResourceDAO dao = new Dao.ResourceDAO();
    private final ActivityService activity;

    ResourceService(ActivityService a) { activity = a; }

    Resource add(String name, String category, int qty, String unit) {
        Resource r = new Resource();
        r.name = name; r.category = category; r.quantity = qty; r.unit = unit;
        r.id = dao.insert(r);
        activity.log("Resource added: " + name + " x" + qty + " " + unit);
        return r;
    }
    List<Resource> all() { return dao.findAll(); }
    Resource find(int id) { return dao.findById(id); }
    void restock(Resource r, int qty) {
        dao.restock(r.id, qty);
        activity.log("Restocked " + r.name + " +" + qty + " " + r.unit);
    }
    void remove(Resource r) {
        dao.remove(r.id);
        activity.log("Resource removed: " + r.name);
    }
    boolean allocate(Resource r, Incident incident, int qty) {
        if (!dao.allocate(r.id, incident.id, qty)) return false;
        activity.log("Allocated " + qty + " " + r.unit + " of " + r.name + " to Incident #" + incident.id, incident.id);
        return true;
    }
    List<String[]> allocations() { return dao.findAllocations(); }
}

// ================================================================== dashboard / reports
class ReportService {
    private final Dao.ReportDAO dao = new Dao.ReportDAO();

    int totalIncidents() { return dao.scalar("SELECT COUNT(*) FROM incidents"); }
    int pendingRequests() { return dao.scalar("SELECT COUNT(*) FROM emergency_requests WHERE status='Pending'"); }
    int availableTeams() { return dao.scalar("SELECT COUNT(*) FROM rescue_teams WHERE availability='Available'"); }
    int completedOperations() { return dao.scalar("SELECT COUNT(*) FROM incidents WHERE status='Completed'"); }
    int activeIncidents() { return dao.scalar("SELECT COUNT(*) FROM incidents WHERE status<>'Completed'"); }
    int criticalOpen() { return dao.scalar("SELECT COUNT(*) FROM incidents WHERE severity='Critical' AND status<>'Completed'"); }
    int totalTeams() { return dao.scalar("SELECT COUNT(*) FROM rescue_teams"); }
    int lowStockItems() { return dao.scalar("SELECT COUNT(*) FROM resources WHERE quantity<" + ResourceService.LOW_STOCK); }
    List<Dao.Group> byDisaster() { return dao.grouped("disaster_type", new String[]{"Flood", "Fire", "Earthquake", "Accident"}); }
    List<Dao.Group> bySeverity() { return dao.grouped("severity", new String[]{"Low", "Medium", "High", "Critical"}); }
}
