#pragma once
#include <string>
#include "LinkedStack.h"

namespace dsa {

// Stack (LIFO) of the most recent emergency activities.
// NOTE: in-memory view only. Popping an entry does NOT undo anything in MySQL.
class ActivityHistory {
    LinkedStack<std::string> activities;

public:
    void addActivity(const std::string& a) { activities.push(a); }                       // Push
    bool removeLatestActivity(std::string& out) { return activities.pop(out); }          // Pop
    const std::string* latest() const { return activities.peek(); }                      // Peek
    std::vector<std::string> displayHistory() const { return activities.toVector(); }    // TOP -> BOTTOM
    std::size_t size() const { return activities.size(); }
};

}  // namespace dsa
