// Smart Disaster Management & Emergency Response System (SDMS)
// C++17 console application  |  MySQL (libmysql)  |  Queue / LinkedList / Stack implemented by hand
#include <iostream>

#include "config/Database.h"
#include "services/Services.h"
#include "ui/Console.h"
#include "ui/Menus.h"

using namespace ui;

// Connect (creating the database on first run). Asks for credentials when the login fails.
static bool connectDatabase(db::Settings& settings) {
    settings.load();
    for (int attempt = 1; attempt <= 3; ++attempt) {
        try {
            loading("Connecting to MySQL");
            bool fresh = db::ensureDatabase(settings);
            success("Connected as " + settings.describe() + "  →  database '" + db::DB_NAME + "'");
            if (fresh) info("New database created with sample data.");
            settings.save();
            return true;
        } catch (const std::exception& e) {
            error(e.what());
            if (attempt == 3) break;
            info("Enter your MySQL credentials " + c(GRAY, "(saved to db.properties on success)"));
            std::string user = ask("MySQL user " + c(GRAY, "[root]"));
            settings.user = user.empty() ? "root" : user;
            settings.password = askPassword("MySQL password");
        }
    }
    return false;
}

int main() {
    init();
    clear();
    banner();

    db::Settings settings;
    if (!connectDatabase(settings)) {
        error("Could not connect to MySQL. Make sure the MySQL server is running and the credentials are right.");
        return 1;
    }

    std::string admin = loginScreen();
    if (admin.empty()) {
        error("Too many failed attempts. Goodbye.");
        return 1;
    }

    try {
        svc::ActivityService activity;
        svc::IncidentService incidents(activity);
        svc::EmergencyService emergency(activity);
        svc::TeamService teams(activity, incidents);
        svc::ResourceService resources(activity);
        svc::ReportService reports;
        MainMenu(admin, activity, incidents, emergency, teams, resources, reports).run();
    } catch (const std::exception& e) {
        error(std::string("Fatal error: ") + e.what());
        return 1;
    }
    return 0;
}
