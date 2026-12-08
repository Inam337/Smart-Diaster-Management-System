#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace dsa {

// Hand-written generic Stack (LIFO):  TOP -> [c] -> [b] -> [a] -> BOTTOM
template <class T>
class LinkedStack {
    struct Node {
        T data;
        Node* below;
        Node(T d, Node* b) : data(std::move(d)), below(b) {}
    };
    Node* topNode = nullptr;
    std::size_t count = 0;

public:
    LinkedStack() = default;
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;
    ~LinkedStack() { while (topNode) { Node* n = topNode->below; delete topNode; topNode = n; } }

    // Push - place on TOP, O(1)
    void push(T item) { topNode = new Node(std::move(item), topNode); ++count; }

    // Pop - remove the TOP element, O(1). Returns false when empty.
    bool pop(T& out) {
        if (!topNode) return false;
        Node* n = topNode;
        out = std::move(n->data);
        topNode = n->below;
        delete n;
        --count;
        return true;
    }

    // Peek - view the TOP without removing it (nullptr when empty)
    const T* peek() const { return topNode ? &topNode->data : nullptr; }

    std::vector<T> toVector() const {          // TOP -> BOTTOM
        std::vector<T> out;
        for (Node* cur = topNode; cur; cur = cur->below) out.push_back(cur->data);
        return out;
    }

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
};

}  // namespace dsa
