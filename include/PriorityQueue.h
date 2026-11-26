#ifndef DISPATCH_PRIORITY_QUEUE_H
#define DISPATCH_PRIORITY_QUEUE_H
#include <algorithm>
#include <stdexcept>
#include <vector>
// Custom binary heap. Higher(a,b) means a must be served before b.
template<class T, class Higher> class PriorityQueue {
public:
    void push(const T& value) {
        heap.push_back(value); std::size_t child = heap.size() - 1;
        while (child > 0) {
            std::size_t parent = (child - 1) / 2;
            if (!higher(heap[child], heap[parent])) break;
            std::swap(heap[child], heap[parent]); child = parent;
        }
    }
    const T& top() const {
        if (heap.empty()) throw std::runtime_error("No pending shipments.");
        return heap.front();
    }
    T pop() {
        T result = top(); heap.front() = heap.back(); heap.pop_back();
        if (!heap.empty()) down(0);
        return result;
    }
    template<class P> void removeIf(P predicate) {
        heap.erase(std::remove_if(heap.begin(), heap.end(), predicate), heap.end());
        for (std::size_t i = heap.size() / 2; i > 0; --i) down(i - 1);
    }
    std::size_t size() const { return heap.size(); }
    bool empty() const { return heap.empty(); }
    void swap(PriorityQueue& other) noexcept { heap.swap(other.heap); }
private:
    std::vector<T> heap;
    Higher higher;
    void down(std::size_t parent) {
        while (true) {
            std::size_t best = parent, left = parent * 2 + 1, right = left + 1;
            if (left < heap.size() && higher(heap[left], heap[best])) best = left;
            if (right < heap.size() && higher(heap[right], heap[best])) best = right;
            if (best == parent) break;
            std::swap(heap[parent], heap[best]); parent = best;
        }
    }
};
#endif
