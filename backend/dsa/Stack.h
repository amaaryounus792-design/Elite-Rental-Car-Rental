#pragma once
#include <vector>
#include <string>
#include <stdexcept>

namespace dsa {

class OperationStack {
public:
    void push(const std::string& op) {
        stack_.push_back(op);
        if (stack_.size() > MAX_SIZE) stack_.erase(stack_.begin());
    }

    bool empty() const { return stack_.empty(); }

    std::string peek() const {
        if (stack_.empty()) throw std::runtime_error("Stack empty");
        return stack_.back();
    }

    std::string pop() {
        if (stack_.empty()) throw std::runtime_error("Stack empty");
        std::string v = stack_.back();
        stack_.pop_back();
        return v;
    }

    std::vector<std::string> display() const {
        // most recent first
        return std::vector<std::string>(stack_.rbegin(), stack_.rend());
    }

    int size() const { return (int)stack_.size(); }

private:
    static constexpr size_t MAX_SIZE = 100;
    std::vector<std::string> stack_;
};

} // namespace dsa