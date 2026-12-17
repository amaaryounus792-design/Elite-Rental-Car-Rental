#pragma once
#include <deque>
#include <string>
#include <vector>
#include <stdexcept>

namespace dsa {

class BookingQueue {
public:
    void enqueue(const std::string& bookingId) { q_.push_back(bookingId); }

    bool empty() const { return q_.empty(); }
    int size() const { return (int)q_.size(); }

    std::string front() const {
        if (q_.empty()) throw std::runtime_error("Queue empty");
        return q_.front();
    }

    std::string dequeue() {
        if (q_.empty()) throw std::runtime_error("Queue empty");
        std::string id = q_.front();
        q_.pop_front();
        return id;
    }

    bool contains(const std::string& id) const {
        for (const auto& x : q_) if (x == id) return true;
        return false;
    }

    bool remove(const std::string& id) {
        for (auto it = q_.begin(); it != q_.end(); ++it) {
            if (*it == id) { q_.erase(it); return true; }
        }
        return false;
    }

    std::vector<std::string> snapshot() const {
        return std::vector<std::string>(q_.begin(), q_.end());
    }

    void clear() { q_.clear(); }

private:
    std::deque<std::string> q_;
};

} // namespace dsa