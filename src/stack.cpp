#include "stack.h"

namespace k02 {

std::string actionTypeToString(ActionType type) {
    switch (type) {
        case ActionType::Add:
            return "ADD";
        case ActionType::Update:
            return "UPDATE";
        case ActionType::Delete:
            return "DELETE";
    }
    return "UNKNOWN";
}

ActionStack::ActionStack(int capacity) {
    capacity_ = (capacity > 0) ? capacity : kDefaultCapacity;
}

ActionStack::~ActionStack() {
    clear();
}

bool ActionStack::push(const ActionRecord& record) {
    if (size_ >= capacity_) {
        return false;
    }
    StackNode* node = new StackNode;
    node->data = record;
    node->next = top_;
    top_ = node;
    ++size_;
    return true;
}

bool ActionStack::pop(ActionRecord& out) {
    if (top_ == nullptr) {
        return false;
    }
    StackNode* victim = top_;
    out = victim->data;
    top_ = victim->next;
    delete victim;
    --size_;
    return true;
}

const ActionRecord* ActionStack::peek() const {
    if (top_ == nullptr) {
        return nullptr;
    }
    return &top_->data;
}

bool ActionStack::isEmpty() const {
    return size_ == 0;
}

int ActionStack::size() const {
    return size_;
}

int ActionStack::capacity() const {
    return capacity_;
}

void ActionStack::clear() {
    StackNode* current = top_;
    while (current != nullptr) {
        StackNode* next = current->next;
        delete current;
        current = next;
    }
    top_ = nullptr;
    size_ = 0;
}

std::vector<ActionRecord> ActionStack::snapshotTopDown() const {
    std::vector<ActionRecord> items;
    const StackNode* current = top_;
    while (current != nullptr) {
        items.push_back(current->data);
        current = current->next;
    }
    return items;
}

} // namespace k02
