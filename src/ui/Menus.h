#pragma once
// All menu screens: login, main menu with dashboard, and the six feature menus.
#include "Console.h"
#include "Views.h"
#include "../config/Database.h"
#include "../services/Services.h"

namespace ui {

// ====================================================================== Feature 1: incidents (LinkedList)
class IncidentMenu {
    svc::IncidentService& service;
    const std::vector<std::string> TYPES{"Flood", "Fire", "Earthquake", "Accident"};
    const std::vector<std::string> SEVERITIES{"Low", "Medium", "High", "Critical"};

public:
    explicit IncidentMenu(svc::IncidentService& s) : service(s) {}

    void run() {
        for (;;) {
            clear();
            int ch = menu("Incident Management", "Back to main menu",
                          {"Report new incident",
                           "View all incidents            " + c(GRAY, "(LinkedList traversal)"),
                           "Search incidents              " + c(GRAY, "(LinkedList search)"),
                           "Edit incident details",
                           "Change incident status",
                           "Delete incident               " + c(GRAY, "(LinkedList delete)"),
                           "Show LinkedList diagram"});
            if (ch == 0) return;
            try {
                switch (ch) {
                    case 1: report(); break;
                    case 2: viewAll(); break;
                    case 3: search(); break;
                    case 4: edit(); break;
                    case 5: changeStatus(); break;
                    case 6: remove(); break;
                    case 7: diagram(); break;
                }
            } catch (const std::exception& e) { error(std::string("Database error: ") + e.what()); }
            pause();
        }
    }

private:
    void report() {
        subHeader("Report a new incident");
        std::string type = askChoice("Disaster type", TYPES);
        std::string location = askRequired("Location");
        std::string sev = askChoice("Severity", SEVERITIES);
        std::string desc = ask("Description (optional)");
        Incident i = service.report(type, location, sev, desc);
        success("Incident #" + std::to_string(i.id) + " saved to MySQL and inserted into the linked list.");
    }

    void viewAll() {
        subHeader("All incidents (" + std::to_string(service.count()) + ")");
        showIncidents(service.all());
        int id = askInt("Enter ID to see full details " + c(GRAY, "(0 = skip)"), 0, MAXI);
        if (id != 0) {
            Incident* i = service.find(id);
            if (!i) error("No incident with ID " + std::to_string(id) + "."); else showIncidentDetails(*i);
        }
    }

    void search() {
        subHeader("Search incidents");
        std::string mode = askChoice("Search by", {"Incident ID", "Keyword"});
        if (mode == "Incident ID") {
            int id = askInt("Incident ID", 1, MAXI);
            Incident* i = service.find(id);
            if (!i) error("Incident #" + std::to_string(id) + " not found."); else showIncidentDetails(*i);
        } else {
            std::string k = askRequired("Keyword (type / location / severity / status)");
            auto found = service.search(k);
            info(std::to_string(found.size()) + " match(es) for \"" + k + "\"");
            showIncidents(found);
        }
    }

    void edit() {
        subHeader("Edit incident");
        Incident* i = pickIncident(service, false, "Incident ID to edit");
        if (!i) return;
        Incident copy = *i;
        info("Press ENTER to keep the current value.");
        std::string loc = ask("Location [" + cut(copy.location, 30) + "]");
        if (!loc.empty()) copy.location = loc;
        if (confirm("Change disaster type? (now " + copy.type + ")")) copy.type = askChoice("Disaster type", TYPES);
        if (confirm("Change severity? (now " + copy.severity + ")")) copy.severity = askChoice("Severity", SEVERITIES);
        std::string desc = ask("Description [" + cut(copy.description, 30) + "]");
        if (!desc.empty()) copy.description = desc;
        service.update(copy);
        *i = copy;                                   // update the linked-list node after MySQL succeeded
        success("Incident #" + std::to_string(copy.id) + " updated.");
    }

    void changeStatus() {
        subHeader("Change incident status");
        Incident* i = pickIncident(service, false, "Incident ID");
        if (!i) return;
        Incident copy = *i;
        copy.status = askChoice("New status", {"Reported", "In Progress", "Completed"});
        service.update(copy);
        *i = copy;
        success("Incident #" + std::to_string(copy.id) + " is now " + status(copy.status) + ".");
        if (copy.status == "Completed") warn("Tip: use Rescue Teams > 'Complete operation' to also free the assigned teams.");
    }

    void remove() {
        subHeader("Delete incident");
        Incident* i = pickIncident(service, false, "Incident ID to delete");
        if (!i) return;
        int id = i->id;
        if (confirm("Delete incident #" + std::to_string(id) + " (" + i->type + " at " + i->location + ")?")) {
            service.remove(id);
            success("Incident deleted from MySQL and removed from the linked list.");
        } else info("Cancelled.");
    }

    void diagram() {
        subHeader("Incident LinkedList");
        auto list = service.all();
        if (list.empty()) { warn("The list is empty."); return; }
        std::string sb = "   " + c(GREEN + BOLD, "HEAD ") + c(GRAY, "→ ");
        int shown = 0;
        for (auto& i : list) {
            if (shown == 6) { sb += c(GRAY, "… (" + std::to_string(list.size() - 6) + " more) → "); break; }
            sb += c(CYAN, "[") + c(WHITE + BOLD, std::to_string(i.id)) + c(GRAY, " | ") + typeColor(i.type) + c(CYAN, "]") + c(GRAY, " → ");
            ++shown;
        }
        std::cout << sb << c(RED, "NULL") << "\n";
        info("Size: " + std::to_string(list.size()) + " nodes   |   insert: O(1) at tail   |   search/delete: O(n)");
    }
};

// ====================================================================== Feature 2: requests (Queue)
class RequestMenu {
    svc::EmergencyService& service;
    svc::IncidentService& incidents;
    svc::TeamService& teams;

public:
    RequestMenu(svc::EmergencyService& s, svc::IncidentService& i, svc::TeamService& t) : service(s), incidents(i), teams(t) {}

    void run() {
        for (;;) {
            clear();
            int ch = menu("Emergency Requests", "Back to main menu",
                          {"Register emergency request    " + c(GRAY, "(Enqueue)"),
                           "View pending queue            " + c(GRAY, "(FRONT → REAR)"),
                           "Process next request          " + c(GRAY, "(Dequeue - FIFO)"),
                           "Peek next request             " + c(GRAY, "(view FRONT)"),
                           "View all requests             " + c(GRAY, "(from MySQL)")});
            if (ch == 0) return;
            try {
                switch (ch) {
                    case 1: registerRequest(); break;
                    case 2: viewQueue(); break;
                    case 3: process(); break;
                    case 4: peek(); break;
                    case 5: subHeader("All emergency requests"); showRequests(service.all()); break;
                }
            } catch (const std::exception& e) { error(std::string("Database error: ") + e.what()); }
            pause();
        }
    }

private:
    void registerRequest() {
        subHeader("Register emergency request");
        std::string name = askRequired("Victim name");
        std::string contact = askPhone("Contact number");
        std::string location = askRequired("Request location");
        int incidentId = 0;
        if (!incidents.open().empty() && confirm("Link this request to an existing incident?")) {
            if (Incident* i = pickIncident(incidents, true, "Incident ID")) incidentId = i->id;
        }
        EmergencyRequest r = service.registerRequest(name, contact, location, incidentId);
        success("Request #" + std::to_string(r.id) + " enqueued at the REAR. Position in queue: " + std::to_string(service.pendingCount()));
    }

    void viewQueue() {
        subHeader("Pending request queue (" + std::to_string(service.pendingCount()) + ")");
        auto q = service.pending();
        if (q.empty()) { warn("Queue is empty - no pending requests."); return; }
        std::string sb = "   " + c(GREEN + BOLD, "FRONT ") + c(GRAY, "→ ");
        int shown = 0;
        for (auto& r : q) {
            if (shown == 5) { sb += c(GRAY, "… +" + std::to_string(q.size() - 5) + " "); break; }
            sb += c(CYAN, "[") + c(WHITE + BOLD, "#" + std::to_string(r.id)) + " " + cut(r.victim, 10) + c(CYAN, "] ");
            ++shown;
        }
        std::cout << sb << c(GRAY, "← ") << c(YELLOW + BOLD, "REAR") << "\n\n";
        showRequests(q);
    }

    void peek() {
        subHeader("Peek");
        const EmergencyRequest* r = service.peek();
        if (!r) { warn("Queue is empty."); return; }
        info("Next request to be processed (FRONT of the queue):");
        showRequests({*r});
    }

    void process() {
        subHeader("Process next request (Dequeue)");
        const EmergencyRequest* next = service.peek();
        if (!next) { warn("No pending requests."); return; }
        showRequests({*next});
        if (!confirm("Process this request now?")) { info("Cancelled - request stays at the FRONT."); return; }

        EmergencyRequest r;
        service.processNext(r);
        success("Request #" + std::to_string(r.id) + " (" + r.victim + ") dequeued and marked Processed. " +
                c(GRAY, std::to_string(service.pendingCount()) + " still pending."));

        Incident* incident = r.incidentId ? incidents.find(r.incidentId) : nullptr;
        if (!incident && !incidents.open().empty() && confirm("This request has no incident. Link it to one now?")) {
            incident = pickIncident(incidents, true, "Incident ID");
            if (incident) service.linkIncident(r, incident->id);
        }
        if (!incident || incident->status == "Completed") return;

        auto free = teams.available();
        if (free.empty()) { warn("No rescue team is available right now."); return; }
        if (confirm("Assign a rescue team to Incident #" + std::to_string(incident->id) + " now?")) {
            showTeams(free);
            int id = askInt("Team ID " + c(GRAY, "(0 = cancel)"), 0, MAXI);
            if (id == 0) return;
            auto t = teams.find(id);
            if (!t || t->availability != "Available") { error("That team is not available."); return; }
            teams.assign(*incident, *t);
            success("Team " + t->name + " assigned to Incident #" + std::to_string(incident->id) + ".");
        }
    }
};

// ====================================================================== Feature 3: rescue teams
class TeamMenu {
    svc::TeamService& service;
    svc::IncidentService& incidents;

public:
    TeamMenu(svc::TeamService& s, svc::IncidentService& i) : service(s), incidents(i) {}

    void run() {
        for (;;) {
            clear();
            int ch = menu("Rescue Team Management", "Back to main menu",
                          {"Add rescue team", "View all teams", "View available teams", "Assign team to incident",
                           "Update team status            " + c(GRAY, "(Available / Off Duty)"),
                           "Complete operation            " + c(GRAY, "(frees teams, closes incident)"),
                           "View assignments", "Remove team"});
            if (ch == 0) return;
            try {
                switch (ch) {
                    case 1: add(); break;
                    case 2: subHeader("All rescue teams"); showTeams(service.all()); break;
                    case 3: subHeader("Available teams"); showTeams(service.available()); break;
                    case 4: assign(); break;
                    case 5: updateStatus(); break;
                    case 6: complete(); break;
                    case 7: assignments(); break;
                    case 8: remove(); break;
                }
            } catch (const std::exception& e) {
                std::string m = e.what();
                error("Database error: " + (m.find("Duplicate") != std::string::npos ? "A team with that name already exists." : m));
            }
            pause();
        }
    }

private:
    void add() {
        subHeader("Add rescue team");
        std::string name = askRequired("Team name");
        std::string contact = askPhone("Contact number");
        RescueTeam t = service.add(name, contact);
        success("Team #" + std::to_string(t.id) + " '" + t.name + "' added and marked Available.");
    }

    void assign() {
        subHeader("Assign team to incident");
        auto free = service.available();
        if (free.empty()) { warn("No rescue team is available."); return; }
        Incident* inc = pickIncident(incidents, true, "Incident ID");
        if (!inc) return;
        subHeader("Available teams");
        showTeams(free);
        int id = askInt("Team ID " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        auto t = service.find(id);
        if (!t) { error("No team with ID " + std::to_string(id) + "."); return; }
        if (t->availability != "Available") { error("Team is " + t->availability + " - cannot assign."); return; }
        service.assign(*inc, *t);
        success("Team '" + t->name + "' assigned to Incident #" + std::to_string(inc->id) + " (team now Busy).");
    }

    void updateStatus() {
        subHeader("Update team status");
        showTeams(service.all());
        int id = askInt("Team ID " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        auto t = service.find(id);
        if (!t) { error("No team with ID " + std::to_string(id) + "."); return; }
        if (t->availability == "Busy") { warn("This team is Busy on an incident. Use 'Complete operation' to release it."); return; }
        std::string s = askChoice("New status", {"Available", "Off Duty"});
        service.setAvailability(*t, s);
        success("Team '" + t->name + "' is now " + status(s) + ".");
    }

    void complete() {
        subHeader("Complete operation");
        std::vector<Incident> inProgress;
        for (auto& i : incidents.open()) if (i.status == "In Progress") inProgress.push_back(i);
        if (inProgress.empty()) { warn("No incidents are in progress."); return; }
        showIncidents(inProgress);
        int id = askInt("Incident ID to complete " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        Incident* inc = incidents.find(id);
        if (!inc || inc->status != "In Progress") { error("Incident #" + std::to_string(id) + " is not in progress."); return; }
        if (!confirm("Mark Incident #" + std::to_string(id) + " as completed and release its teams?")) { info("Cancelled."); return; }
        int released = service.completeOperation(*inc);
        success("Incident #" + std::to_string(id) + " completed. " + std::to_string(released) + " team(s) released and set to Available.");
    }

    void assignments() {
        subHeader("Team assignments");
        Rows rows;
        for (auto& r : service.assignments())
            rows.push_back({r[0], r[1], typeColor(r[2]), cut(r[3], 26), r[4], r[5], status(r[6])});
        table({"#", "Incident", "Type", "Location", "Team", "Assigned", "Status"}, rows);
    }

    void remove() {
        subHeader("Remove team");
        showTeams(service.all());
        int id = askInt("Team ID to remove " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        auto t = service.find(id);
        if (!t) { error("No team with ID " + std::to_string(id) + "."); return; }
        if (t->availability == "Busy") { error("Team is Busy on an incident - complete the operation first."); return; }
        if (confirm("Remove team '" + t->name + "'?")) {
            service.remove(*t);
            success("Team removed.");
        }
    }
};

// ====================================================================== Feature 4: resources
class ResourceMenu {
    svc::ResourceService& service;
    svc::IncidentService& incidents;

public:
    ResourceMenu(svc::ResourceService& s, svc::IncidentService& i) : service(s), incidents(i) {}

    void run() {
        for (;;) {
            clear();
            int ch = menu("Resource Management", "Back to main menu",
                          {"Add resource", "View inventory",
                           "Allocate resource to incident " + c(GRAY, "(reduces stock)"),
                           "Restock resource", "View allocations", "Remove resource"});
            if (ch == 0) return;
            try {
                switch (ch) {
                    case 1: add(); break;
                    case 2: subHeader("Inventory"); showResources(service.all()); break;
                    case 3: allocate(); break;
                    case 4: restock(); break;
                    case 5: allocations(); break;
                    case 6: remove(); break;
                }
            } catch (const std::exception& e) {
                std::string m = e.what();
                error("Database error: " + (m.find("Duplicate") != std::string::npos ? "A resource with that name already exists." : m));
            }
            pause();
        }
    }

private:
    std::optional<Resource> pick(const std::string& prompt) {
        showResources(service.all());
        int id = askInt(prompt + c(GRAY, " (0 = cancel)"), 0, MAXI);
        if (id == 0) return std::nullopt;
        auto r = service.find(id);
        if (!r) error("No resource with ID " + std::to_string(id) + ".");
        return r;
    }

    void add() {
        subHeader("Add resource");
        std::string name = askRequired("Resource name");
        std::string category = askChoice("Category", {"Food", "Medicine", "Equipment"});
        int qty = askInt("Quantity", 0, 1000000);
        std::string unit = askRequired("Unit (packs, kits, pieces ...)");
        Resource r = service.add(name, category, qty, unit);
        success("Resource #" + std::to_string(r.id) + " '" + name + "' added with " + std::to_string(qty) + " " + unit + ".");
    }

    void allocate() {
        subHeader("Allocate resource");
        auto r = pick("Resource ID");
        if (!r) return;
        Incident* inc = pickIncident(incidents, true, "Allocate to Incident ID");
        if (!inc) return;
        int qty = askInt("Quantity to allocate (available " + std::to_string(r->quantity) + " " + r->unit + ")", 1, 1000000);
        if (service.allocate(*r, *inc, qty))
            success(std::to_string(qty) + " " + r->unit + " of " + r->name + " allocated to Incident #" + std::to_string(inc->id) + ". Stock updated.");
        else
            error("Not enough stock. Only " + std::to_string(r->quantity) + " " + r->unit + " available.");
    }

    void restock() {
        subHeader("Restock resource");
        auto r = pick("Resource ID");
        if (!r) return;
        int qty = askInt("Quantity to add", 1, 1000000);
        service.restock(*r, qty);
        success(r->name + " restocked by " + std::to_string(qty) + " " + r->unit + ".");
    }

    void allocations() {
        subHeader("Resource allocations");
        Rows rows;
        for (auto& r : service.allocations()) rows.push_back({r[0], r[1], r[2], r[3], r[4], typeColor(r[5]), r[6]});
        table({"#", "Resource", "Qty", "Unit", "Incident", "Type", "Date"}, rows);
    }

    void remove() {
        subHeader("Remove resource");
        auto r = pick("Resource ID to remove");
        if (!r) return;
        if (confirm("Remove '" + r->name + "' and its allocation records?")) {
            service.remove(*r);
            success("Resource removed.");
        }
    }
};

// ====================================================================== Feature 5: history (Stack)
class HistoryMenu {
    svc::ActivityService& activity;
    svc::IncidentService& incidents;

public:
    HistoryMenu(svc::ActivityService& a, svc::IncidentService& i) : activity(a), incidents(i) {}

    void run() {
        for (;;) {
            clear();
            int ch = menu("Emergency Activity History", "Back to main menu",
                          {"View activity stack           " + c(GRAY, "(TOP = newest)"),
                           "Peek latest activity          " + c(GRAY, "(Stack peek)"),
                           "Pop latest activity           " + c(GRAY, "(Stack pop - memory only)"),
                           "Push a manual note            " + c(GRAY, "(Stack push + MySQL log)"),
                           "Recently completed operations",
                           "Full activity log             " + c(GRAY, "(from MySQL)")});
            if (ch == 0) return;
            try {
                switch (ch) {
                    case 1: view(); break;
                    case 2: peek(); break;
                    case 3: pop(); break;
                    case 4: push(); break;
                    case 5: completed(); break;
                    case 6: fullLog(); break;
                }
            } catch (const std::exception& e) { error(std::string("Database error: ") + e.what()); }
            pause();
        }
    }

private:
    void view() {
        subHeader("Activity stack (" + std::to_string(activity.size()) + " entries)");
        auto items = activity.history();
        if (items.empty()) { warn("Stack is empty."); return; }
        const int w = 66;
        std::cout << "   " << c(GREEN + BOLD, "TOP ▼") << "\n   " << c(CYAN, "┌" + rep("─", w) + "┐") << "\n";
        int n = 0;
        for (auto& s : items) {
            if (n++ == 10) {
                std::cout << "   " << c(CYAN, "│") << c(GRAY, pad(" … " + std::to_string(items.size() - 10) + " older entries", w)) << c(CYAN, "│") << "\n";
                break;
            }
            std::string text = " " + cut(s, w - 2);
            std::cout << "   " << c(CYAN, "│") << (n == 1 ? c(GREEN + BOLD, pad(text, w)) : pad(text, w)) << c(CYAN, "│") << "\n";
        }
        std::cout << "   " << c(CYAN, "└" + rep("─", w) + "┘") << "\n   " << c(RED + BOLD, "BOTTOM") << "\n";
    }

    void peek() {
        subHeader("Peek");
        const std::string* top = activity.peekLatest();
        if (!top) warn("Stack is empty."); else info("Latest activity: " + c(GREEN + BOLD, *top));
    }

    void pop() {
        subHeader("Pop");
        std::string top;
        if (!activity.popLatest(top)) { warn("Stack is empty - nothing to pop."); return; }
        success("Popped: " + top);
        warn("Only the in-memory stack changed. The MySQL activity log is NOT undone.");
    }

    void push() {
        subHeader("Push a manual note");
        activity.log("Note: " + askRequired("Activity note"));
        success("Pushed onto the stack and saved to the activity log.");
    }

    void completed() {
        subHeader("Recently completed operations");
        auto done = incidents.completed();
        Rows rows;
        for (size_t i = done.size(); i-- > 0 && rows.size() < 10;)
            rows.push_back({std::to_string(done[i].id), typeColor(done[i].type), cut(done[i].location, 28),
                            severity(done[i].severity), done[i].reportedAt});
        table({"ID", "Type", "Location", "Severity", "Reported"}, rows);
    }

    void fullLog() {
        subHeader("Activity log (latest 30)");
        Rows rows;
        for (auto& r : activity.databaseLog(30)) rows.push_back({r[0], cut(r[1], 72)});
        table({"When", "Activity"}, rows);
    }
};

// ====================================================================== Feature 6: dashboard & reports
class ReportMenu {
    svc::ReportService& reports;

public:
    explicit ReportMenu(svc::ReportService& r) : reports(r) {}

    void showCards() {
        ui::cards({"Total Incidents", "Pending Requests", "Available Teams", "Completed Ops"},
                  {std::to_string(reports.totalIncidents()), std::to_string(reports.pendingRequests()),
                   std::to_string(reports.availableTeams()), std::to_string(reports.completedOperations())},
                  {CYAN, YELLOW, GREEN, MAGENTA});
    }

    void run() {
        clear();
        header("Admin Dashboard & Reports");
        try {
            std::cout << "\n";
            showCards();
            subHeader("Situation overview");
            int low = reports.lowStockItems();
            info("Active incidents: " + c(YELLOW + BOLD, std::to_string(reports.activeIncidents())) +
                 "   Critical & open: " + c(RED + BOLD, std::to_string(reports.criticalOpen())) +
                 "   Teams total: " + c(WHITE + BOLD, std::to_string(reports.totalTeams())) +
                 "   Low-stock items: " + c(low > 0 ? RED + BOLD : GREEN, std::to_string(low)));

            subHeader("Disaster-wise report");
            auto byType = reports.byDisaster();
            int mx = 0;
            for (auto& e : byType) mx = std::max(mx, e.second[0]);
            Rows rows;
            for (auto& e : byType)
                rows.push_back({typeColor(e.first), std::to_string(e.second[0]), c(GREEN, std::to_string(e.second[1])),
                                c(YELLOW, std::to_string(e.second[2])), bar(e.second[0], mx, 24, CYAN)});
            table({"Disaster", "Total", "Completed", "Active", "Share"}, rows);

            subHeader("Severity report");
            auto bySev = reports.bySeverity();
            mx = 0;
            for (auto& e : bySev) mx = std::max(mx, e.second[0]);
            rows.clear();
            for (auto& e : bySev) {
                std::string col = e.first == "Low" ? GREEN : e.first == "Medium" ? YELLOW : e.first == "High" ? ORANGE : RED;
                rows.push_back({severity(e.first), std::to_string(e.second[0]), c(GREEN, std::to_string(e.second[1])),
                                c(YELLOW, std::to_string(e.second[2])), bar(e.second[0], mx, 24, col)});
            }
            table({"Severity", "Total", "Completed", "Active", "Share"}, rows);
            if (low > 0)
                warn(std::to_string(low) + " resource(s) below " + std::to_string(svc::ResourceService::LOW_STOCK) +
                     " units - check Resource Management.");
        } catch (const std::exception& e) { error(std::string("Database error: ") + e.what()); }
        pause();
    }
};

// ====================================================================== login
// Returns the admin's full name, or "" after 3 failed attempts.
inline std::string loginScreen() {
    header("Administrator Login");
    info("Default account:  " + c(WHITE + BOLD, "admin") + c(GRAY, " / ") + c(WHITE + BOLD, "admin123"));
    std::cout << "\n";
    for (int attempt = 1; attempt <= 3; ++attempt) {
        std::string user = askRequired("Username");
        std::string pass = askPassword("Password");
        try {
            auto rows = db::conn().query("SELECT full_name FROM admins WHERE username=" + db::conn().q(user) +
                                         " AND password_hash=SHA2(" + db::conn().q(pass) + ",256)");
            if (!rows.empty()) {
                success("Welcome, " + rows[0][0] + "!");
                sleepMs(700);
                return rows[0][0];
            }
        } catch (const std::exception& e) { error(std::string("Database error: ") + e.what()); }
        error("Invalid username or password (" + std::to_string(attempt) + "/3).");
    }
    return "";
}

// ====================================================================== main menu
class MainMenu {
    std::string adminName;
    svc::ActivityService& activity;
    svc::EmergencyService& emergency;
    IncidentMenu incidentMenu;
    RequestMenu requestMenu;
    TeamMenu teamMenu;
    ResourceMenu resourceMenu;
    HistoryMenu historyMenu;
    ReportMenu reportMenu;

public:
    MainMenu(std::string name, svc::ActivityService& a, svc::IncidentService& i, svc::EmergencyService& e,
             svc::TeamService& t, svc::ResourceService& r, svc::ReportService& rep)
        : adminName(std::move(name)), activity(a), emergency(e), incidentMenu(i), requestMenu(e, i, t),
          teamMenu(t, i), resourceMenu(r, i), historyMenu(a, i), reportMenu(rep) {}

    void run() {
        for (;;) {
            clear();
            banner();
            std::cout << c(GRAY, "  Logged in as ") << c(WHITE + BOLD, adminName) << c(GRAY, "   |   Queue: ")
                      << c(YELLOW + BOLD, std::to_string(emergency.pendingCount()) + " pending") << c(GRAY, "   |   Stack: ")
                      << c(GREEN + BOLD, std::to_string(activity.size()) + " activities") << "\n\n";
            try { reportMenu.showCards(); } catch (const std::exception& e) { error(std::string("Dashboard unavailable: ") + e.what()); }

            int ch = menu("Main Menu", "Logout & exit",
                          {c(RED, "▲") + " Incident Management       " + c(GRAY, "LinkedList"),
                           c(YELLOW, "▲") + " Emergency Requests        " + c(GRAY, "Queue (FIFO)"),
                           c(GREEN, "▲") + " Rescue Teams",
                           c(CYAN, "▲") + " Resources & Inventory",
                           c(MAGENTA, "▲") + " Activity History          " + c(GRAY, "Stack (LIFO)"),
                           c(BLUE, "▲") + " Dashboard & Reports"});
            switch (ch) {
                case 1: incidentMenu.run(); break;
                case 2: requestMenu.run(); break;
                case 3: teamMenu.run(); break;
                case 4: resourceMenu.run(); break;
                case 5: historyMenu.run(); break;
                case 6: reportMenu.run(); break;
                default: std::cout << "\n"; success("Logged out. Stay safe!"); return;
            }
        }
    }
};

}  // namespace ui
