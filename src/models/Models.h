#pragma once
#include <string>

struct Incident {
    int id = 0;
    std::string type, location, severity, description, status, reportedAt;
};

struct EmergencyRequest {
    int id = 0;
    std::string victim, contact, location;
    int incidentId = 0;                 // 0 = not linked to an incident
    std::string status, createdAt;
};

struct RescueTeam {
    int id = 0;
    std::string name, contact, availability;
};

struct Resource {
    int id = 0;
    std::string name, category;
    int quantity = 0;
    std::string unit;
};
