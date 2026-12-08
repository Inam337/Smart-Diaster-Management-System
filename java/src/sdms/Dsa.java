package sdms;

import java.util.ArrayList;
import java.util.List;
import java.util.function.Predicate;

// Hand-written generic singly linked list:  head -> [data|next] -> [data|next] -> ... -> null
class SinglyLinkedList<T> {
    private static class Node<T> {
        T data;
        Node<T> next;
        Node(T d) { data = d; }
    }
    private Node<T> head, tail;
    private int count;

    // Insert at the beginning - O(1)
    void insertFirst(T d) {
        Node<T> n = new Node<>(d);
        n.next = head;
        head = n;
        if (tail == null) tail = n;
        count++;
    }

    // Insert at the end - O(1) thanks to the tail pointer
    void insertLast(T d) {
        Node<T> n = new Node<>(d);
        if (head == null) head = tail = n;
        else { tail.next = n; tail = n; }
        count++;
    }

    // Delete the first node that matches - O(n)
    boolean deleteFirstMatch(Predicate<T> match) {
        Node<T> prev = null, cur = head;
        while (cur != null) {
            if (match.test(cur.data)) {
                if (prev != null) prev.next = cur.next; else head = cur.next;
                if (cur == tail) tail = prev;
                count--;
                return true;
            }
            prev = cur;
            cur = cur.next;
        }
        return false;
    }

    // Search - first match or null - O(n)
    T find(Predicate<T> match) {
        for (Node<T> cur = head; cur != null; cur = cur.next)
            if (match.test(cur.data)) return cur.data;
        return null;
    }

    List<T> findAll(Predicate<T> match) {
        List<T> out = new ArrayList<>();
        for (Node<T> cur = head; cur != null; cur = cur.next)
            if (match.test(cur.data)) out.add(cur.data);
        return out;
    }

    // Traversal head -> tail
    List<T> toList() {
        List<T> out = new ArrayList<>(count);
        for (Node<T> cur = head; cur != null; cur = cur.next) out.add(cur.data);
        return out;
    }

    int size() { return count; }
    boolean isEmpty() { return count == 0; }
}

// Hand-written generic Queue (FIFO):  FRONT -> [a] -> [b] -> [c] <- REAR
class LinkedQueue<T> {
    private static class Node<T> {
        T data;
        Node<T> next;
        Node(T d) { data = d; }
    }
    private Node<T> front, rear;
    private int count;

    // Enqueue - add at the REAR, O(1)
    void enqueue(T item) {
        Node<T> n = new Node<>(item);
        if (rear == null) front = rear = n;
        else { rear.next = n; rear = n; }
        count++;
    }

    // Dequeue - remove from the FRONT, O(1). Returns null when empty.
    T dequeue() {
        if (front == null) return null;
        Node<T> n = front;
        front = n.next;
        if (front == null) rear = null;
        count--;
        return n.data;
    }

    // Peek - look at the FRONT without removing it (null when empty)
    T peek() { return front == null ? null : front.data; }

    List<T> toList() {                       // FRONT -> REAR
        List<T> out = new ArrayList<>();
        for (Node<T> cur = front; cur != null; cur = cur.next) out.add(cur.data);
        return out;
    }

    int size() { return count; }
    boolean isEmpty() { return count == 0; }
}

// Hand-written generic Stack (LIFO):  TOP -> [c] -> [b] -> [a] -> BOTTOM
class LinkedStack<T> {
    private static class Node<T> {
        T data;
        Node<T> below;
        Node(T d, Node<T> b) { data = d; below = b; }
    }
    private Node<T> top;
    private int count;

    // Push - place on TOP, O(1)
    void push(T item) { top = new Node<>(item, top); count++; }

    // Pop - remove the TOP element, O(1). Returns null when empty.
    T pop() {
        if (top == null) return null;
        Node<T> n = top;
        top = n.below;
        count--;
        return n.data;
    }

    // Peek - view the TOP without removing it (null when empty)
    T peek() { return top == null ? null : top.data; }

    List<T> toList() {                       // TOP -> BOTTOM
        List<T> out = new ArrayList<>();
        for (Node<T> cur = top; cur != null; cur = cur.below) out.add(cur.data);
        return out;
    }

    int size() { return count; }
    boolean isEmpty() { return count == 0; }
}

// Queue (FIFO) of pending emergency requests: the first request in is the first processed.
class EmergencyQueue {
    private final LinkedQueue<EmergencyRequest> requests = new LinkedQueue<>();

    void addRequest(EmergencyRequest r) { requests.enqueue(r); }               // Enqueue
    EmergencyRequest processRequest() { return requests.dequeue(); }           // Dequeue
    EmergencyRequest peekNext() { return requests.peek(); }                    // Peek
    List<EmergencyRequest> displayRequests() { return requests.toList(); }
    int size() { return requests.size(); }
}

// Linked list of incident records kept in memory: insert, delete, search, traverse.
class IncidentList {
    private final SinglyLinkedList<Incident> incidents = new SinglyLinkedList<>();

    void addIncident(Incident i) { incidents.insertLast(i); }                  // Insert
    boolean removeIncident(int id) { return incidents.deleteFirstMatch(i -> i.id == id); }   // Delete
    Incident searchById(int id) { return incidents.find(i -> i.id == id); }    // Search
    List<Incident> search(String keyword) {                                    // Search (keyword)
        String k = keyword.toLowerCase();
        return incidents.findAll(i -> i.type.toLowerCase().contains(k) || i.location.toLowerCase().contains(k)
                || i.severity.toLowerCase().contains(k) || i.status.toLowerCase().contains(k));
    }
    List<Incident> displayIncidents() { return incidents.toList(); }           // Traverse
    int size() { return incidents.size(); }
}

// Stack (LIFO) of the most recent emergency activities.
// NOTE: in-memory view only. Popping an entry does NOT undo anything in MySQL.
class ActivityHistory {
    private final LinkedStack<String> activities = new LinkedStack<>();

    void addActivity(String a) { activities.push(a); }                         // Push
    String removeLatestActivity() { return activities.pop(); }                 // Pop
    String latest() { return activities.peek(); }                              // Peek
    List<String> displayHistory() { return activities.toList(); }              // TOP -> BOTTOM
    int size() { return activities.size(); }
}
