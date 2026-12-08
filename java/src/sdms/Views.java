package sdms;

import java.util.List;

import static sdms.Ui.*;

// Shared table renderers and pickers used by several menus.
final class Views {
    private Views() {}

    static void showIncidents(List<Incident> list) {
        List<String[]> rows = rows();
        for (Incident i : list)
            rows.add(row(String.valueOf(i.id), typeColor(i.type), cut(i.location, 28), severity(i.severity), status(i.status), i.reportedAt));
        table(new String[]{"ID", "Type", "Location", "Severity", "Status", "Reported"}, rows);
    }

    static void showIncidentDetails(Incident i) {
        details("Incident #" + i.id, new String[][]{{"Type", typeColor(i.type)},
                {"Location", i.location},
                {"Severity", severity(i.severity)},
                {"Status", status(i.status)},
                {"Reported", i.reportedAt},
                {"Description", i.description.isEmpty() ? "-" : i.description}});
    }

    static void showRequests(List<EmergencyRequest> list) {
        List<String[]> rows = rows();
        for (EmergencyRequest r : list)
            rows.add(row(String.valueOf(r.id), r.victim, r.contact, cut(r.location, 26),
                    r.incidentId == 0 ? c(GRAY, "-") : "#" + r.incidentId, status(r.status), r.createdAt));
        table(new String[]{"Req", "Victim", "Contact", "Location", "Incident", "Status", "Received"}, rows);
    }

    static void showTeams(List<RescueTeam> list) {
        List<String[]> rows = rows();
        for (RescueTeam t : list) rows.add(row(String.valueOf(t.id), t.name, t.contact, status(t.availability)));
        table(new String[]{"ID", "Team Name", "Contact", "Availability"}, rows);
    }

    static void showResources(List<Resource> list) {
        List<String[]> rows = rows();
        for (Resource r : list) {
            boolean low = r.quantity < ResourceService.LOW_STOCK;
            rows.add(row(String.valueOf(r.id), r.name, r.category,
                    low ? c(RED + BOLD, String.valueOf(r.quantity)) : c(GREEN, String.valueOf(r.quantity)), r.unit,
                    low ? c(RED, "LOW STOCK") : c(GREEN, "OK")));
        }
        table(new String[]{"ID", "Resource", "Category", "Qty", "Unit", "Stock"}, rows);
    }

    // Show incidents and let the user pick one by ID; null if cancelled.
    static Incident pickIncident(IncidentService service, boolean openOnly, String prompt) {
        List<Incident> list = openOnly ? service.open() : service.all();
        if (list.isEmpty()) {
            warn(openOnly ? "There are no open incidents." : "There are no incidents.");
            return null;
        }
        showIncidents(list);
        for (;;) {
            int id = askInt(prompt + c(GRAY, " (0 = cancel)"), 0, MAXI);
            if (id == 0) return null;
            Incident i = service.find(id);
            if (i == null) { error("No incident with ID " + id + "."); continue; }
            if (openOnly && i.status.equals("Completed")) { error("Incident #" + id + " is already completed."); continue; }
            return i;
        }
    }
}
