#include "LinkedList.h"

namespace dsa {

ActivityList::~ActivityList() {
    while (head_) {
        ActivityNode* tmp = head_;
        head_ = head_->next;
        delete tmp;
    }
}

void ActivityList::insertHead(const std::string& id, const std::string& description, const std::string& timestamp) {
    auto* n = new ActivityNode{id, description, timestamp, head_};
    head_ = n;
    ++length_;
}

std::vector<ActivityNode> ActivityList::traverse(int limit) const {
    std::vector<ActivityNode> out;
    ActivityNode* cur = head_;
    while (cur && (int)out.size() < limit) {
        out.push_back(*cur);
        cur = cur->next;
    }
    return out;
}

const ActivityNode* ActivityList::search(const std::string& id) const {
    ActivityNode* cur = head_;
    while (cur) {
        if (cur->id == id) return cur;
        cur = cur->next;
    }
    return nullptr;
}

bool ActivityList::remove(const std::string& id) {
    ActivityNode* cur = head_;
    ActivityNode* prev = nullptr;
    while (cur) {
        if (cur->id == id) {
            if (prev) prev->next = cur->next;
            else head_ = cur->next;
            delete cur;
            --length_;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

} // namespace dsa