#pragma once
#include <string>
#include <vector>

namespace dsa {

struct ActivityNode {
    std::string id;
    std::string description;
    std::string timestamp;
    ActivityNode* next = nullptr;
};

class ActivityList {
public:
    ActivityList() = default;
    ~ActivityList();

    // Insert at head (most recent first)
    void insertHead(const std::string& id, const std::string& description, const std::string& timestamp);

    // Traverse and return up to `limit` recent activities
    std::vector<ActivityNode> traverse(int limit = 20) const;

    // Search by id
    const ActivityNode* search(const std::string& id) const;

    // Delete by id
    bool remove(const std::string& id);

    int size() const { return length_; }

private:
    ActivityNode* head_ = nullptr;
    int length_ = 0;
};

} // namespace dsa