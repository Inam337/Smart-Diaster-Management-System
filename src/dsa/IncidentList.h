#pragma once
#include <algorithm>
#include <cctype>
#include "SinglyLinkedList.h"
#include "../models/Models.h"

namespace dsa {

// Linked list of incident records kept in memory: insert, delete, search, traverse.
class IncidentList {
    SinglyLinkedList<Incident> incidents;

    static std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        return s;
    }

public:
    void addIncident(const Incident& i) { incidents.insertLast(i); }                    // Insert
    bool removeIncident(int id) {                                                       // Delete
        return incidents.deleteFirstMatch([id](const Incident& i) { return i.id == id; });
    }
    Incident* searchById(int id) {                                                      // Search
        return incidents.find([id](const Incident& i) { return i.id == id; });
    }
    std::vector<Incident> search(const std::string& keyword) const {                    // Search (keyword)
        std::string k = lower(keyword);
        return incidents.findAll([&k](const Incident& i) {
            return lower(i.type).find(k) != std::string::npos || lower(i.location).find(k) != std::string::npos ||
                   lower(i.severity).find(k) != std::string::npos || lower(i.status).find(k) != std::string::npos;
        });
    }
    std::vector<Incident> displayIncidents() const { return incidents.toVector(); }     // Traverse
    std::size_t size() const { return incidents.size(); }
};

}  // namespace dsa
