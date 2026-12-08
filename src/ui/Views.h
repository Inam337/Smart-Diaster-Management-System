#pragma once
// Shared table renderers and pickers used by several menus.
#include "Console.h"
#include "../models/Models.h"
#include "../services/Services.h"

namespace ui {

inline void showIncidents(const std::vector<Incident>& list) {
    Rows rows;
    for (auto& i : list)
        rows.push_back({std::to_string(i.id), typeColor(i.type), cut(i.location, 28), severity(i.severity), status(i.status), i.reportedAt});
    table({"ID", "Type", "Location", "Severity", "Status", "Reported"}, rows);
}

inline void showIncidentDetails(const Incident& i) {
    details("Incident #" + std::to_string(i.id), {{"Type", typeColor(i.type)},
                                                  {"Location", i.location},
                                                  {"Severity", severity(i.severity)},
                                                  {"Status", status(i.status)},
                                                  {"Reported", i.reportedAt},
                                                  {"Description", i.description.empty() ? "-" : i.description}});
}

inline void showRequests(const std::vector<EmergencyRequest>& list) {
    Rows rows;
    for (auto& r : list)
        rows.push_back({std::to_string(r.id), r.victim, r.contact, cut(r.location, 26),
                        r.incidentId == 0 ? c(GRAY, "-") : "#" + std::to_string(r.incidentId), status(r.status), r.createdAt});
    table({"Req", "Victim", "Contact", "Location", "Incident", "Status", "Received"}, rows);
}

inline void showTeams(const std::vector<RescueTeam>& list) {
    Rows rows;
    for (auto& t : list) rows.push_back({std::to_string(t.id), t.name, t.contact, status(t.availability)});
    table({"ID", "Team Name", "Contact", "Availability"}, rows);
}

inline void showResources(const std::vector<Resource>& list) {
    Rows rows;
    for (auto& r : list) {
        bool low = r.quantity < svc::ResourceService::LOW_STOCK;
        rows.push_back({std::to_string(r.id), r.name, r.category,
                        low ? c(RED + BOLD, std::to_string(r.quantity)) : c(GREEN, std::to_string(r.quantity)), r.unit,
                        low ? c(RED, "LOW STOCK") : c(GREEN, "OK")});
    }
    table({"ID", "Resource", "Category", "Qty", "Unit", "Stock"}, rows);
}

// Show incidents and let the user pick one by ID; nullptr if cancelled.
inline Incident* pickIncident(svc::IncidentService& service, bool openOnly, const std::string& prompt) {
    auto list = openOnly ? service.open() : service.all();
    if (list.empty()) {
        warn(openOnly ? "There are no open incidents." : "There are no incidents.");
        return nullptr;
    }
    showIncidents(list);
    for (;;) {
        int id = askInt(prompt + c(GRAY, " (0 = cancel)"), 0, MAXI);
        if (id == 0) return nullptr;
        Incident* i = service.find(id);
        if (!i) { error("No incident with ID " + std::to_string(id) + "."); continue; }
        if (openOnly && i->status == "Completed") { error("Incident #" + std::to_string(id) + " is already completed."); continue; }
        return i;
    }
}

}  // namespace ui
