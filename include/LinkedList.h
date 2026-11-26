#ifndef DISPATCH_LINKED_LIST_H
#define DISPATCH_LINKED_LIST_H
#include <cstddef>
#include <stdexcept>
#include <utility>

// Owns nodes. Copy operations duplicate nodes instead of sharing raw pointers.
// Node<T> inside LinkedList<T>, and Queue<T> containing LinkedList<T>, show
// cascading templates. Values themselves follow their own copy semantics.
template<class T> class Node {
public:
    explicit Node(const T& value) : data(value), next(nullptr) {}
    const T& getData() const { return data; }
    T& getData() { return data; }
    Node<T>* getNext() const { return next; }
    void setNext(Node<T>* value) { next = value; }
private:
    T data;
    Node<T>* next;
};

template<class T> class LinkedList {
public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}
    LinkedList(const LinkedList& other) : LinkedList() {
        try { other.forEach([this](const T& x) { pushBack(x); }); }
        catch (...) { clear(); throw; }
    }
    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) { LinkedList copy(other); swap(copy); }
        return *this;
    }
    ~LinkedList() { clear(); }
    void swap(LinkedList& other) noexcept {
        std::swap(head, other.head); std::swap(tail, other.tail);
        std::swap(count, other.count);
    }
    void pushBack(const T& value) {
        Node<T>* node = new Node<T>(value);
        if (tail) tail->setNext(node); else head = node;
        tail = node; ++count;
    }
    const T& front() const {
        if (!head) throw std::runtime_error("Structure is empty.");
        return head->getData();
    }
    T popFront() {
        T value = front();
        Node<T>* old = head; head = head->getNext(); delete old;
        if (!head) tail = nullptr;
        --count; return value;
    }
    template<class Predicate> bool removeIf(Predicate match) {
        Node<T>* previous = nullptr;
        for (Node<T>* p = head; p; p = p->getNext()) {
            if (match(p->getData())) {
                if (previous) previous->setNext(p->getNext()); else head = p->getNext();
                if (tail == p) tail = previous;
                delete p; --count; return true;
            }
            previous = p;
        }
        return false;
    }
    template<class Function> void forEach(Function function) const {
        for (const Node<T>* p = head; p; p = p->getNext()) function(static_cast<const T&>(p->getData()));
    }
    template<class Predicate> T* findIf(Predicate match) {
        for (Node<T>* p = head; p; p = p->getNext()) if (match(p->getData())) return &p->getData();
        return nullptr;
    }
    template<class Predicate> const T* findIf(Predicate match) const {
        for (const Node<T>* p = head; p; p = p->getNext()) if (match(p->getData())) return &p->getData();
        return nullptr;
    }
    bool empty() const { return count == 0; }
    std::size_t size() const { return count; }
    void clear() noexcept {
        while (head) { Node<T>* next = head->getNext(); delete head; head = next; }
        tail = nullptr; count = 0;
    }
private:
    Node<T>* head;
    Node<T>* tail;
    std::size_t count;
};
#endif
