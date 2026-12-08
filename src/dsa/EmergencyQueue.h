#pragma once
#include "LinkedQueue.h"
#include "../models/Models.h"

namespace dsa {

// Queue (FIFO) of pending emergency requests: the first request in is the first processed.
class EmergencyQueue {
    LinkedQueue<EmergencyRequest> requests;

public:
    void addRequest(const EmergencyRequest& r) { requests.enqueue(r); }              // Enqueue
    bool processRequest(EmergencyRequest& out) { return requests.dequeue(out); }     // Dequeue
    const EmergencyRequest* peekNext() const { return requests.peek(); }             // Peek
    std::vector<EmergencyRequest> displayRequests() const { return requests.toVector(); }
    std::size_t size() const { return requests.size(); }
};

}  // namespace dsa
