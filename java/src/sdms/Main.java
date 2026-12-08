package sdms;

import static sdms.Ui.*;

// Smart Disaster Management & Emergency Response System (SDMS)
// Java console application  |  MySQL (JDBC)  |  Queue / LinkedList / Stack implemented by hand
public class Main {

    // Connect (creating the database on first run). Asks for credentials when the login fails.
    private static boolean connectDatabase(Db.Settings settings) {
        settings.load();
        for (int attempt = 1; attempt <= 3; attempt++) {
            try {
                loading("Connecting to MySQL");
                boolean fresh = Db.ensureDatabase(settings);
                success("Connected as " + settings.describe() + "  →  database '" + Db.DB_NAME + "'");
                if (fresh) info("New database created with sample data.");
                settings.save();
                return true;
            } catch (RuntimeException e) {
                error(String.valueOf(e.getMessage()));
                if (attempt == 3) break;
                info("Enter your MySQL credentials " + c(GRAY, "(saved to db.properties on success)"));
                String user = ask("MySQL user " + c(GRAY, "[root]"));
                settings.user = user.isEmpty() ? "root" : user;
                settings.password = askPassword("MySQL password");
            }
        }
        return false;
    }

    public static void main(String[] args) {
        init();
        clear();
        banner();

        Db.Settings settings = new Db.Settings();
        if (!connectDatabase(settings)) {
            error("Could not connect to MySQL. Make sure the MySQL server is running and the credentials are right.");
            flush();
            System.exit(1);
        }

        String admin = Login.screen();
        if (admin.isEmpty()) {
            error("Too many failed attempts. Goodbye.");
            flush();
            System.exit(1);
        }

        try {
            ActivityService activity = new ActivityService();
            IncidentService incidents = new IncidentService(activity);
            EmergencyService emergency = new EmergencyService(activity);
            TeamService teams = new TeamService(activity, incidents);
            ResourceService resources = new ResourceService(activity);
            ReportService reports = new ReportService();
            new MainMenu(admin, activity, incidents, emergency, teams, resources, reports).run();
        } catch (RuntimeException e) {
            error("Fatal error: " + e.getMessage());
            flush();
            System.exit(1);
        } finally {
            Db.close();
            flush();
        }
    }
}
