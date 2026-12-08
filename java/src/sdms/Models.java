package sdms;

class Incident {
    int id;
    String type = "", location = "", severity = "", description = "", status = "", reportedAt = "";

    Incident() {}
    Incident(int id, String type, String location, String severity, String description, String status, String reportedAt) {
        this.id = id; this.type = type; this.location = location; this.severity = severity;
        this.description = description; this.status = status; this.reportedAt = reportedAt;
    }
    void copyFrom(Incident o) {
        type = o.type; location = o.location; severity = o.severity;
        description = o.description; status = o.status; reportedAt = o.reportedAt;
    }
    Incident copy() { return new Incident(id, type, location, severity, description, status, reportedAt); }
}

class EmergencyRequest {
    int id;
    String victim = "", contact = "", location = "";
    int incidentId;                       // 0 = not linked to an incident
    String status = "", createdAt = "";

    EmergencyRequest() {}
    EmergencyRequest(int id, String victim, String contact, String location, int incidentId, String status, String createdAt) {
        this.id = id; this.victim = victim; this.contact = contact; this.location = location;
        this.incidentId = incidentId; this.status = status; this.createdAt = createdAt;
    }
}

class RescueTeam {
    int id;
    String name = "", contact = "", availability = "";

    RescueTeam() {}
    RescueTeam(int id, String name, String contact, String availability) {
        this.id = id; this.name = name; this.contact = contact; this.availability = availability;
    }
}

class Resource {
    int id;
    String name = "", category = "";
    int quantity;
    String unit = "";

    Resource() {}
    Resource(int id, String name, String category, int quantity, String unit) {
        this.id = id; this.name = name; this.category = category; this.quantity = quantity; this.unit = unit;
    }
}
