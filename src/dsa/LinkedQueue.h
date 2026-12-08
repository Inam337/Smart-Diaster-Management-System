#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace dsa {

// Hand-written generic Queue (FIFO):  FRONT -> [a] -> [b] -> [c] <- REAR
template <class T>
class LinkedQueue {
    struct Node {
        T data;
        Node* next;
        explicit Node(T d) : data(std::move(d)), next(nullptr) {}
    };
    Node* front = nullptr;
    Node* rear = nullptr;
    std::size_t count = 0;

public:
    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;
    ~LinkedQueue() { while (front) { Node* n = front->next; delete front; front = n; } }

    // Enqueue - add at the REAR, O(1)
    void enqueue(T item) {
        Node* n = new Node(std::move(item));
        if (!rear) front = rear = n;
        else { rear->next = n; rear = n; }
        ++count;
    }

    // Dequeue - remove from the FRONT, O(1). Returns false when empty.
    bool dequeue(T& out) {
        if (!front) return false;
        Node* n = front;
        out = std::move(n->data);
        front = n->next;
        if (!front) rear = nullptr;
        delete n;
        --count;
        return true;
    }

    // Peek - look at the FRONT without removing it (nullptr when empty)
    const T* peek() const { return front ? &front->data : nullptr; }

    std::vector<T> toVector() const {          // FRONT -> REAR
        std::vector<T> out;
        for (Node* cur = front; cur; cur = cur->next) out.push_back(cur->data);
        return out;
    }

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
};

}  // namespace dsa
