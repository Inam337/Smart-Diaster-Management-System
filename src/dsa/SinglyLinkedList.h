#pragma once
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace dsa {

// Hand-written generic singly linked list:  head -> [data|next] -> [data|next] -> ... -> nullptr
template <class T>
class SinglyLinkedList {
    struct Node {
        T data;
        Node* next;
        explicit Node(T d) : data(std::move(d)), next(nullptr) {}
    };
    Node* head = nullptr;
    Node* tail = nullptr;
    std::size_t count = 0;

public:
    SinglyLinkedList() = default;
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;
    ~SinglyLinkedList() { clear(); }

    // Insert at the beginning - O(1)
    void insertFirst(T d) {
        Node* n = new Node(std::move(d));
        n->next = head;
        head = n;
        if (!tail) tail = n;
        ++count;
    }

    // Insert at the end - O(1) thanks to the tail pointer
    void insertLast(T d) {
        Node* n = new Node(std::move(d));
        if (!head) head = tail = n;
        else { tail->next = n; tail = n; }
        ++count;
    }

    // Delete the first node that matches - O(n)
    bool deleteFirstMatch(const std::function<bool(const T&)>& match) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur) {
            if (match(cur->data)) {
                if (prev) prev->next = cur->next; else head = cur->next;
                if (cur == tail) tail = prev;
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // Search - pointer to the first match (or nullptr) - O(n)
    T* find(const std::function<bool(const T&)>& match) {
        for (Node* cur = head; cur; cur = cur->next)
            if (match(cur->data)) return &cur->data;
        return nullptr;
    }

    std::vector<T> findAll(const std::function<bool(const T&)>& match) const {
        std::vector<T> out;
        for (Node* cur = head; cur; cur = cur->next)
            if (match(cur->data)) out.push_back(cur->data);
        return out;
    }

    // Traversal head -> tail
    std::vector<T> toVector() const {
        std::vector<T> out;
        out.reserve(count);
        for (Node* cur = head; cur; cur = cur->next) out.push_back(cur->data);
        return out;
    }

    void clear() {
        while (head) { Node* n = head->next; delete head; head = n; }
        tail = nullptr;
        count = 0;
    }

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
};

}  // namespace dsa
