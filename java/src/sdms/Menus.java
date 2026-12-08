package sdms;

import java.util.ArrayList;
import java.util.List;

import static sdms.Ui.*;
import static sdms.Views.*;

// ====================================================================== Feature 1: incidents (LinkedList)
class IncidentMenu {
    private final IncidentService service;
    private static final String[] TYPES = {"Flood", "Fire", "Earthquake", "Accident"};
    private static final String[] SEVERITIES = {"Low", "Medium", "High", "Critical"};

    IncidentMenu(IncidentService s) { service = s; }

    void run() {
        for (;;) {
            clear();
            int ch = menu("Incident Management", "Back to main menu",
                    "Report new incident",
                    "View all incidents            " + c(GRAY, "(LinkedList traversal)"),
                    "Search incidents              " + c(GRAY, "(LinkedList search)"),
                    "Edit incident details",
                    "Change incident status",
                    "Delete incident               " + c(GRAY, "(LinkedList delete)"),
                    "Show LinkedList diagram");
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
            } catch (RuntimeException e) { error("Database error: " + e.getMessage()); }
            pause();
        }
    }

    private void report() {
        subHeader("Report a new incident");
        String type = askChoice("Disaster type", TYPES);
        String location = askRequired("Location");
        String sev = askChoice("Severity", SEVERITIES);
        String desc = ask("Description (optional)");
        Incident i = service.report(type, location, sev, desc);
        success("Incident #" + i.id + " saved to MySQL and inserted into the linked list.");
    }

    private void viewAll() {
        subHeader("All incidents (" + service.count() + ")");
        showIncidents(service.all());
        int id = askInt("Enter ID to see full details " + c(GRAY, "(0 = skip)"), 0, MAXI);
        if (id != 0) {
            Incident i = service.find(id);
            if (i == null) error("No incident with ID " + id + "."); else showIncidentDetails(i);
        }
    }

    private void search() {
        subHeader("Search incidents");
        String mode = askChoice("Search by", "Incident ID", "Keyword");
        if (mode.equals("Incident ID")) {
            int id = askInt("Incident ID", 1, MAXI);
            Incident i = service.find(id);
            if (i == null) error("Incident #" + id + " not found."); else showIncidentDetails(i);
        } else {
            String k = askRequired("Keyword (type / location / severity / status)");
            List<Incident> found = service.search(k);
            info(found.size() + " match(es) for \"" + k + "\"");
            showIncidents(found);
        }
    }

    private void edit() {
        subHeader("Edit incident");
        Incident i = pickIncident(service, false, "Incident ID to edit");
        if (i == null) return;
        Incident copy = i.copy();
        info("Press ENTER to keep the current value.");
        String loc = ask("Location [" + cut(copy.location, 30) + "]");
        if (!loc.isEmpty()) copy.location = loc;
        if (confirm("Change disaster type? (now " + copy.type + ")")) copy.type = askChoice("Disaster type", TYPES);
        if (confirm("Change severity? (now " + copy.severity + ")")) copy.severity = askChoice("Severity", SEVERITIES);
        String desc = ask("Description [" + cut(copy.description, 30) + "]");
        if (!desc.isEmpty()) copy.description = desc;
        service.update(copy);
        i.copyFrom(copy);                              // update the linked-list node after MySQL succeeded
        success("Incident #" + copy.id + " updated.");
    }

    private void changeStatus() {
        subHeader("Change incident status");
        Incident i = pickIncident(service, false, "Incident ID");
        if (i == null) return;
        Incident copy = i.copy();
        copy.status = askChoice("New status", "Reported", "In Progress", "Completed");
        service.update(copy);
        i.copyFrom(copy);
        success("Incident #" + copy.id + " is now " + status(copy.status) + ".");
        if (copy.status.equals("Completed")) warn("Tip: use Rescue Teams > 'Complete operation' to also free the assigned teams.");
    }

    private void remove() {
        subHeader("Delete incident");
        Incident i = pickIncident(service, false, "Incident ID to delete");
        if (i == null) return;
        int id = i.id;
        if (confirm("Delete incident #" + id + " (" + i.type + " at " + i.location + ")?")) {
            service.remove(id);
            success("Incident deleted from MySQL and removed from the linked list.");
        } else info("Cancelled.");
    }

    private void diagram() {
        subHeader("Incident LinkedList");
        List<Incident> list = service.all();
        if (list.isEmpty()) { warn("The list is empty."); return; }
        StringBuilder sb = new StringBuilder("   " + c(GREEN + BOLD, "HEAD ") + c(GRAY, "→ "));
        int shown = 0;
        for (Incident i : list) {
            if (shown == 6) { sb.append(c(GRAY, "… (" + (list.size() - 6) + " more) → ")); break; }
            sb.append(c(CYAN, "[")).append(c(WHITE + BOLD, String.valueOf(i.id))).append(c(GRAY, " | "))
              .append(typeColor(i.type)).append(c(CYAN, "]")).append(c(GRAY, " → "));
            shown++;
        }
        println(sb + c(RED, "NULL"));
        info("Size: " + list.size() + " nodes   |   insert: O(1) at tail   |   search/delete: O(n)");
    }
}

// ====================================================================== Feature 2: requests (Queue)
class RequestMenu {
    private final EmergencyService service;
    private final IncidentService incidents;
    private final TeamService teams;

    RequestMenu(EmergencyService s, IncidentService i, TeamService t) { service = s; incidents = i; teams = t; }

    void run() {
        for (;;) {
            clear();
            int ch = menu("Emergency Requests", "Back to main menu",
                    "Register emergency request    " + c(GRAY, "(Enqueue)"),
                    "View pending queue            " + c(GRAY, "(FRONT → REAR)"),
                    "Process next request          " + c(GRAY, "(Dequeue - FIFO)"),
                    "Peek next request             " + c(GRAY, "(view FRONT)"),
                    "View all requests             " + c(GRAY, "(from MySQL)"));
            if (ch == 0) return;
            try {
                switch (ch) {
                    case 1: registerRequest(); break;
                    case 2: viewQueue(); break;
                    case 3: process(); break;
                    case 4: peek(); break;
                    case 5: subHeader("All emergency requests"); showRequests(service.all()); break;
                }
            } catch (RuntimeException e) { error("Database error: " + e.getMessage()); }
            pause();
        }
    }

    private void registerRequest() {
        subHeader("Register emergency request");
        String name = askRequired("Victim name");
        String contact = askPhone("Contact number");
        String location = askRequired("Request location");
        int incidentId = 0;
        if (!incidents.open().isEmpty() && confirm("Link this request to an existing incident?")) {
            Incident i = pickIncident(incidents, true, "Incident ID");
            if (i != null) incidentId = i.id;
        }
        EmergencyRequest r = service.registerRequest(name, contact, location, incidentId);
        success("Request #" + r.id + " enqueued at the REAR. Position in queue: " + service.pendingCount());
    }

    private void viewQueue() {
        subHeader("Pending request queue (" + service.pendingCount() + ")");
        List<EmergencyRequest> q = service.pending();
        if (q.isEmpty()) { warn("Queue is empty - no pending requests."); return; }
        StringBuilder sb = new StringBuilder("   " + c(GREEN + BOLD, "FRONT ") + c(GRAY, "→ "));
        int shown = 0;
        for (EmergencyRequest r : q) {
            if (shown == 5) { sb.append(c(GRAY, "… +" + (q.size() - 5) + " ")); break; }
            sb.append(c(CYAN, "[")).append(c(WHITE + BOLD, "#" + r.id)).append(" ").append(cut(r.victim, 10)).append(c(CYAN, "] "));
            shown++;
        }
        println(sb + c(GRAY, "← ") + c(YELLOW + BOLD, "REAR") + "\n");
        showRequests(q);
    }

    private void peek() {
        subHeader("Peek");
        EmergencyRequest r = service.peek();
        if (r == null) { warn("Queue is empty."); return; }
        info("Next request to be processed (FRONT of the queue):");
        showRequests(List.of(r));
    }

    private void process() {
        subHeader("Process next request (Dequeue)");
        EmergencyRequest next = service.peek();
        if (next == null) { warn("No pending requests."); return; }
        showRequests(List.of(next));
        if (!confirm("Process this request now?")) { info("Cancelled - request stays at the FRONT."); return; }

        EmergencyRequest r = service.processNext();
        success("Request #" + r.id + " (" + r.victim + ") dequeued and marked Processed. " + c(GRAY, service.pendingCount() + " still pending."));

        Incident incident = r.incidentId != 0 ? incidents.find(r.incidentId) : null;
        if (incident == null && !incidents.open().isEmpty() && confirm("This request has no incident. Link it to one now?")) {
            incident = pickIncident(incidents, true, "Incident ID");
            if (incident != null) service.linkIncident(r, incident.id);
        }
        if (incident == null || incident.status.equals("Completed")) return;

        List<RescueTeam> free = teams.available();
        if (free.isEmpty()) { warn("No rescue team is available right now."); return; }
        if (confirm("Assign a rescue team to Incident #" + incident.id + " now?")) {
            showTeams(free);
            int id = askInt("Team ID " + c(GRAY, "(0 = cancel)"), 0, MAXI);
            if (id == 0) return;
            RescueTeam t = teams.find(id);
            if (t == null || !t.availability.equals("Available")) { error("That team is not available."); return; }
            teams.assign(incident, t);
            success("Team " + t.name + " assigned to Incident #" + incident.id + ".");
        }
    }
}

// ====================================================================== Feature 3: rescue teams
class TeamMenu {
    private final TeamService service;
    private final IncidentService incidents;

    TeamMenu(TeamService s, IncidentService i) { service = s; incidents = i; }

    void run() {
        for (;;) {
            clear();
            int ch = menu("Rescue Team Management", "Back to main menu",
                    "Add rescue team", "View all teams", "View available teams", "Assign team to incident",
                    "Update team status            " + c(GRAY, "(Available / Off Duty)"),
                    "Complete operation            " + c(GRAY, "(frees teams, closes incident)"),
                    "View assignments", "Remove team");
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
            } catch (RuntimeException e) {
                String m = String.valueOf(e.getMessage());
                error("Database error: " + (m.contains("Duplicate") ? "A team with that name already exists." : m));
            }
            pause();
        }
    }

    private void add() {
        subHeader("Add rescue team");
        String name = askRequired("Team name");
        String contact = askPhone("Contact number");
        RescueTeam t = service.add(name, contact);
        success("Team #" + t.id + " '" + t.name + "' added and marked Available.");
    }

    private void assign() {
        subHeader("Assign team to incident");
        List<RescueTeam> free = service.available();
        if (free.isEmpty()) { warn("No rescue team is available."); return; }
        Incident inc = pickIncident(incidents, true, "Incident ID");
        if (inc == null) return;
        subHeader("Available teams");
        showTeams(free);
        int id = askInt("Team ID " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        RescueTeam t = service.find(id);
        if (t == null) { error("No team with ID " + id + "."); return; }
        if (!t.availability.equals("Available")) { error("Team is " + t.availability + " - cannot assign."); return; }
        service.assign(inc, t);
        success("Team '" + t.name + "' assigned to Incident #" + inc.id + " (team now Busy).");
    }

    private void updateStatus() {
        subHeader("Update team status");
        showTeams(service.all());
        int id = askInt("Team ID " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        RescueTeam t = service.find(id);
        if (t == null) { error("No team with ID " + id + "."); return; }
        if (t.availability.equals("Busy")) { warn("This team is Busy on an incident. Use 'Complete operation' to release it."); return; }
        String s = askChoice("New status", "Available", "Off Duty");
        service.setAvailability(t, s);
        success("Team '" + t.name + "' is now " + status(s) + ".");
    }

    private void complete() {
        subHeader("Complete operation");
        List<Incident> inProgress = new ArrayList<>();
        for (Incident i : incidents.open()) if (i.status.equals("In Progress")) inProgress.add(i);
        if (inProgress.isEmpty()) { warn("No incidents are in progress."); return; }
        showIncidents(inProgress);
        int id = askInt("Incident ID to complete " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        Incident inc = incidents.find(id);
        if (inc == null || !inc.status.equals("In Progress")) { error("Incident #" + id + " is not in progress."); return; }
        if (!confirm("Mark Incident #" + id + " as completed and release its teams?")) { info("Cancelled."); return; }
        int released = service.completeOperation(inc);
        success("Incident #" + id + " completed. " + released + " team(s) released and set to Available.");
    }

    private void assignments() {
        subHeader("Team assignments");
        List<String[]> rows = rows();
        for (String[] r : service.assignments())
            rows.add(row(r[0], r[1], typeColor(r[2]), cut(r[3], 26), r[4], r[5], status(r[6])));
        table(new String[]{"#", "Incident", "Type", "Location", "Team", "Assigned", "Status"}, rows);
    }

    private void remove() {
        subHeader("Remove team");
        showTeams(service.all());
        int id = askInt("Team ID to remove " + c(GRAY, "(0 = cancel)"), 0, MAXI);
        if (id == 0) return;
        RescueTeam t = service.find(id);
        if (t == null) { error("No team with ID " + id + "."); return; }
        if (t.availability.equals("Busy")) { error("Team is Busy on an incident - complete the operation first."); return; }
        if (confirm("Remove team '" + t.name + "'?")) {
            service.remove(t);
            success("Team removed.");
        }
    }
}
