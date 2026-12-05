// Question Two (c) - Luggage boot: linked-list stack class template (C++17)
#pragma once
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T>
class LinkedStack {
    struct Node {
        T value;
        Node* next;
        Node(T v, Node* n) : value(std::move(v)), next(n) {}
    };

public:
    // Test instrumentation: number of nodes currently allocated by ALL stacks of this T.
    // It must return to its starting value after every stack is destroyed.
    static inline std::size_t liveNodes = 0;

    LinkedStack() = default;
    LinkedStack(const LinkedStack&) = delete;             // copying would double-free; forbidden
    LinkedStack& operator=(const LinkedStack&) = delete;
    ~LinkedStack() { clear(); }                           // frees EVERY node

    void push(T value) {                                  // O(1)
        top_ = new Node(std::move(value), top_);          // if new throws, nothing has changed
        ++size_; ++liveNodes;
    }

    T pop() {                                             // O(1); returns the removed parcel
        if (!top_) throw std::underflow_error("LinkedStack::pop - the boot is empty");
        Node* old = top_;
        T value = std::move(old->value);
        top_ = old->next;
        delete old;
        --size_; --liveNodes;
        return value;
    }

    T& top() {                                            // O(1)
        if (!top_) throw std::underflow_error("LinkedStack::top - the boot is empty");
        return top_->value;
    }
    const T& top() const {
        if (!top_) throw std::underflow_error("LinkedStack::top - the boot is empty");
        return top_->value;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return top_ == nullptr; }

    // Print bottom -> top WITHOUT unloading: collect the nodes top->bottom, then walk backwards.
    // O(n) time, O(n) extra space, stack contents untouched. (Question Two (e), way 2.)
    void printBottomToTop(std::ostream& os) const {
        std::vector<const T*> items;
        items.reserve(size_);
        for (const Node* p = top_; p; p = p->next) items.push_back(&p->value);
        os << "[";
        for (std::size_t i = items.size(); i-- > 0;) {
            os << *items[i];
            if (i) os << ", ";
        }
        os << "]";
    }

private:
    void clear() noexcept {
        while (top_) {
            Node* next = top_->next;
            delete top_;
            top_ = next;
            --liveNodes;
        }
        size_ = 0;
    }

    Node* top_ = nullptr;
    std::size_t size_ = 0;
};
