// Question Two (c) - Boarding line: circular-buffer queue class template (C++17)
#pragma once
#include <cstddef>
#include <stdexcept>
#include <vector>

template <typename T>
class RingQueue {
public:
    explicit RingQueue(std::size_t capacity) : data_(capacity) {
        if (capacity == 0) throw std::invalid_argument("RingQueue: capacity must be at least 1");
    }

    // Convention: head_ = index of the FRONT element; tail_ = index where the NEXT element goes.
    bool enqueue(const T& value) {                 // O(1); false = refused because the bus is full
        if (full()) return false;
        data_[tail_] = value;
        tail_ = (tail_ + 1) % data_.size();        // wrap-around
        ++count_;
        return true;
    }

    T dequeue() {                                  // O(1); the passenger boards
        if (empty()) throw std::underflow_error("RingQueue::dequeue - the line is empty");
        T value = data_[head_];
        head_ = (head_ + 1) % data_.size();        // wrap-around
        --count_;
        return value;
    }

    const T& front() const {
        if (empty()) throw std::underflow_error("RingQueue::front - the line is empty");
        return data_[head_];
    }

    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == data_.size(); }
    std::size_t size() const { return count_; }
    std::size_t capacity() const { return data_.size(); }
    std::size_t head() const { return head_; }
    std::size_t tail() const { return tail_; }

    std::vector<T> toVector() const {              // front -> back, for tests and tracing
        std::vector<T> out;
        for (std::size_t i = 0; i < count_; ++i) out.push_back(data_[(head_ + i) % data_.size()]);
        return out;
    }

private:
    std::vector<T> data_;
    std::size_t head_ = 0, tail_ = 0, count_ = 0;
};
