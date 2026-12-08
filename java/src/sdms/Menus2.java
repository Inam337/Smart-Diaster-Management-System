package sdms;

import java.util.List;

import static sdms.Ui.*;
import static sdms.Views.*;

// ====================================================================== Feature 4: resources
class ResourceMenu {
    private final ResourceService service;
    private final IncidentService incidents;

    ResourceMenu(ResourceService s, IncidentService i) { service = s; incidents = i; }

    void run() {
        for (;;) {
            clear();
            int ch = menu("Resource Management", "Back to main menu",
                    "Add resource", "View inventory",
                    "Allocate resource to incident " + c(GRAY, "(reduces stock)"),
                    "Restock resource", "View allocations", "Remove resource");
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
            } catch (RuntimeException e) {
                String m = String.valueOf(e.getMessage());
                error("Database error: " + (m.contains("Duplicate") ? "A resource with that name already exists." : m));
            }
            pause();
        }
    }

    private Resource pick(String prompt) {
        showResources(service.all());
        int id = askInt(prompt + c(GRAY, " (0 = cancel)"), 0, MAXI);
        if (id == 0) return null;
        Resource r = service.find(id);
        if (r == null) error("No resource with ID " + id + ".");
        return r;
    }

    private void add() {
        subHeader("Add resource");
        String name = askRequired("Resource name");
        String category = askChoice("Category", "Food", "Medicine", "Equipment");
        int qty = askInt("Quantity", 0, 1000000);
        String unit = askRequired("Unit (packs, kits, pieces ...)");
        Resource r = service.add(name, category, qty, unit);
        success("Resource #" + r.id + " '" + name + "' added with " + qty + " " + unit + ".");
    }

    private void allocate() {
        subHeader("Allocate resource");
        Resource r = pick("Resource ID");
        if (r == null) return;
        Incident inc = pickIncident(incidents, true, "Allocate to Incident ID");
        if (inc == null) return;
        int qty = askInt("Quantity to allocate (available " + r.quantity + " " + r.unit + ")", 1, 1000000);
        if (service.allocate(r, inc, qty))
            success(qty + " " + r.unit + " of " + r.name + " allocated to Incident #" + inc.id + ". Stock updated.");
        else
            error("Not enough stock. Only " + r.quantity + " " + r.unit + " available.");
    }

    private void restock() {
        subHeader("Restock resource");
        Resource r = pick("Resource ID");
        if (r == null) return;
        int qty = askInt("Quantity to add", 1, 1000000);
        service.restock(r, qty);
        success(r.name + " restocked by " + qty + " " + r.unit + ".");
    }

    private void allocations() {
        subHeader("Resource allocations");
        List<String[]> rows = rows();
        for (String[] r : service.allocations()) rows.add(row(r[0], r[1], r[2], r[3], r[4], typeColor(r[5]), r[6]));
        table(new String[]{"#", "Resource", "Qty", "Unit", "Incident", "Type", "Date"}, rows);
    }

    private void remove() {
        subHeader("Remove resource");
        Resource r = pick("Resource ID to remove");
        if (r == null) return;
        if (confirm("Remove '" + r.name + "' and its allocation records?")) {
            service.remove(r);
            success("Resource removed.");
        }
    }
}

// ====================================================================== Feature 5: history (Stack)
class HistoryMenu {
    private final ActivityService activity;
    private final IncidentService incidents;

    HistoryMenu(ActivityService a, IncidentService i) { activity = a; incidents = i; }

    void run() {
        for (;;) {
            clear();
            int ch = menu("Emergency Activity History", "Back to main menu",
                    "View activity stack           " + c(GRAY, "(TOP = newest)"),
                    "Peek latest activity          " + c(GRAY, "(Stack peek)"),
                    "Pop latest activity           " + c(GRAY, "(Stack pop - memory only)"),
                    "Push a manual note            " + c(GRAY, "(Stack push + MySQL log)"),
                    "Recently completed operations",
                    "Full activity log             " + c(GRAY, "(from MySQL)"));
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
            } catch (RuntimeException e) { error("Database error: " + e.getMessage()); }
            pause();
        }
    }

    private void view() {
        subHeader("Activity stack (" + activity.size() + " entries)");
        List<String> items = activity.history();
        if (items.isEmpty()) { warn("Stack is empty."); return; }
        final int w = 66;
        println("   " + c(GREEN + BOLD, "TOP ▼") + "\n   " + c(CYAN, "┌" + rep("─", w) + "┐"));
        int n = 0;
        for (String s : items) {
            if (n++ == 10) {
                println("   " + c(CYAN, "│") + c(GRAY, pad(" … " + (items.size() - 10) + " older entries", w)) + c(CYAN, "│"));
                break;
            }
            String text = " " + cut(s, w - 2);
            println("   " + c(CYAN, "│") + (n == 1 ? c(GREEN + BOLD, pad(text, w)) : pad(text, w)) + c(CYAN, "│"));
        }
        println("   " + c(CYAN, "└" + rep("─", w) + "┘") + "\n   " + c(RED + BOLD, "BOTTOM"));
    }

    private void peek() {
        subHeader("Peek");
        String top = activity.peekLatest();
        if (top == null) warn("Stack is empty."); else info("Latest activity: " + c(GREEN + BOLD, top));
    }

    private void pop() {
        subHeader("Pop");
        String top = activity.popLatest();
        if (top == null) { warn("Stack is empty - nothing to pop."); return; }
        success("Popped: " + top);
        warn("Only the in-memory stack changed. The MySQL activity log is NOT undone.");
    }

    private void push() {
        subHeader("Push a manual note");
        activity.log("Note: " + askRequired("Activity note"));
        success("Pushed onto the stack and saved to the activity log.");
    }

    private void completed() {
        subHeader("Recently completed operations");
        List<Incident> done = incidents.completed();
        List<String[]> rows = rows();
        for (int i = done.size() - 1; i >= 0 && rows.size() < 10; i--) {
            Incident d = done.get(i);
            rows.add(row(String.valueOf(d.id), typeColor(d.type), cut(d.location, 28), severity(d.severity), d.reportedAt));
        }
        table(new String[]{"ID", "Type", "Location", "Severity", "Reported"}, rows);
    }

    private void fullLog() {
        subHeader("Activity log (latest 30)");
        List<String[]> rows = rows();
        for (String[] r : activity.databaseLog(30)) rows.add(row(r[0], cut(r[1], 72)));
        table(new String[]{"When", "Activity"}, rows);
    }
}

// ====================================================================== Feature 6: dashboard & reports
class ReportMenu {
    private final ReportService reports;

    ReportMenu(ReportService r) { reports = r; }

    void showCards() {
        cards(new String[]{"Total Incidents", "Pending Requests", "Available Teams", "Completed Ops"},
                new String[]{String.valueOf(reports.totalIncidents()), String.valueOf(reports.pendingRequests()),
                        String.valueOf(reports.availableTeams()), String.valueOf(reports.completedOperations())},
                new String[]{CYAN, YELLOW, GREEN, MAGENTA});
    }

    void run() {
        clear();
        header("Admin Dashboard & Reports");
        try {
            println("");
            showCards();
            subHeader("Situation overview");
            int low = reports.lowStockItems();
            info("Active incidents: " + c(YELLOW + BOLD, String.valueOf(reports.activeIncidents())) +
                    "   Critical & open: " + c(RED + BOLD, String.valueOf(reports.criticalOpen())) +
                    "   Teams total: " + c(WHITE + BOLD, String.valueOf(reports.totalTeams())) +
                    "   Low-stock items: " + c(low > 0 ? RED + BOLD : GREEN, String.valueOf(low)));

            subHeader("Disaster-wise report");
            List<Dao.Group> byType = reports.byDisaster();
            int mx = 0;
            for (Dao.Group g : byType) mx = Math.max(mx, g.total);
            List<String[]> rows = rows();
            for (Dao.Group g : byType)
                rows.add(row(typeColor(g.key), String.valueOf(g.total), c(GREEN, String.valueOf(g.completed)),
                        c(YELLOW, String.valueOf(g.active)), bar(g.total, mx, 24, CYAN)));
            table(new String[]{"Disaster", "Total", "Completed", "Active", "Share"}, rows);

            subHeader("Severity report");
            List<Dao.Group> bySev = reports.bySeverity();
            mx = 0;
            for (Dao.Group g : bySev) mx = Math.max(mx, g.total);
            rows = rows();
            for (Dao.Group g : bySev) {
                String col = g.key.equals("Low") ? GREEN : g.key.equals("Medium") ? YELLOW : g.key.equals("High") ? ORANGE : RED;
                rows.add(row(severity(g.key), String.valueOf(g.total), c(GREEN, String.valueOf(g.completed)),
                        c(YELLOW, String.valueOf(g.active)), bar(g.total, mx, 24, col)));
            }
            table(new String[]{"Severity", "Total", "Completed", "Active", "Share"}, rows);
            if (low > 0)
                warn(low + " resource(s) below " + ResourceService.LOW_STOCK + " units - check Resource Management.");
        } catch (RuntimeException e) { error("Database error: " + e.getMessage()); }
        pause();
    }
}

// ====================================================================== login
final class Login {
    private Login() {}

    // Returns the admin's full name, or "" after 3 failed attempts.
    static String screen() {
        header("Administrator Login");
        info("Default account:  " + c(WHITE + BOLD, "admin") + c(GRAY, " / ") + c(WHITE + BOLD, "admin123"));
        println("");
        for (int attempt = 1; attempt <= 3; attempt++) {
            String user = askRequired("Username");
            String pass = askPassword("Password");
            try {
                List<String[]> rows = Db.query("SELECT full_name FROM admins WHERE username=? AND password_hash=SHA2(?,256)", user, pass);
                if (!rows.isEmpty()) {
                    success("Welcome, " + rows.get(0)[0] + "!");
                    sleepMs(700);
                    return rows.get(0)[0];
                }
            } catch (RuntimeException e) { error("Database error: " + e.getMessage()); }
            error("Invalid username or password (" + attempt + "/3).");
        }
        return "";
    }
}

// ====================================================================== main menu
class MainMenu {
    private final String adminName;
    private final ActivityService activity;
    private final EmergencyService emergency;
    private final IncidentMenu incidentMenu;
    private final RequestMenu requestMenu;
    private final TeamMenu teamMenu;
    private final ResourceMenu resourceMenu;
    private final HistoryMenu historyMenu;
    private final ReportMenu reportMenu;

    MainMenu(String name, ActivityService a, IncidentService i, EmergencyService e, TeamService t, ResourceService r, ReportService rep) {
        adminName = name; activity = a; emergency = e;
        incidentMenu = new IncidentMenu(i);
        requestMenu = new RequestMenu(e, i, t);
        teamMenu = new TeamMenu(t, i);
        resourceMenu = new ResourceMenu(r, i);
        historyMenu = new HistoryMenu(a, i);
        reportMenu = new ReportMenu(rep);
    }

    void run() {
        for (;;) {
            clear();
            banner();
            println(c(GRAY, "  Logged in as ") + c(WHITE + BOLD, adminName) + c(GRAY, "   |   Queue: ")
                    + c(YELLOW + BOLD, emergency.pendingCount() + " pending") + c(GRAY, "   |   Stack: ")
                    + c(GREEN + BOLD, activity.size() + " activities") + "\n");
            try { reportMenu.showCards(); } catch (RuntimeException e) { error("Dashboard unavailable: " + e.getMessage()); }

            int ch = menu("Main Menu", "Logout & exit",
                    c(RED, "▲") + " Incident Management       " + c(GRAY, "LinkedList"),
                    c(YELLOW, "▲") + " Emergency Requests        " + c(GRAY, "Queue (FIFO)"),
                    c(GREEN, "▲") + " Rescue Teams",
                    c(CYAN, "▲") + " Resources & Inventory",
                    c(MAGENTA, "▲") + " Activity History          " + c(GRAY, "Stack (LIFO)"),
                    c(BLUE, "▲") + " Dashboard & Reports");
            switch (ch) {
                case 1: incidentMenu.run(); break;
                case 2: requestMenu.run(); break;
                case 3: teamMenu.run(); break;
                case 4: resourceMenu.run(); break;
                case 5: historyMenu.run(); break;
                case 6: reportMenu.run(); break;
                default: println(""); success("Logged out. Stay safe!"); return;
            }
        }
    }
}
