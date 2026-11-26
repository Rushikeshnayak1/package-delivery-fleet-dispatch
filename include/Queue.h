#ifndef DISPATCH_QUEUE_H
#define DISPATCH_QUEUE_H
#include "LinkedList.h"
// FIFO: the first available driver is assigned first.
template<class T> class Queue {
public:
    void enqueue(const T& item) { items.pushBack(item); }
    T dequeue() { return items.popFront(); }
    const T& front() const { return items.front(); }
    bool empty() const { return items.empty(); }
    std::size_t size() const { return items.size(); }
    bool remove(const T& value) { return items.removeIf([&](const T& x) { return x == value; }); }
    template<class F> void forEach(F f) const { items.forEach(f); }
    void swap(Queue& other) noexcept { items.swap(other.items); }
private:
    LinkedList<T> items;
};
#endif
