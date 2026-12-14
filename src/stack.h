#pragma once

#include "candidate.h"

#include <string>
#include <vector>

namespace k02 {

enum class ActionType { Add, Update, Delete };

std::string actionTypeToString(ActionType type);

struct ActionRecord {
    ActionType type = ActionType::Add;
    std::string description;
    std::string id;
    Candidate before; // salinan record sebelum aksi (untuk Undo Update/Delete)
};

// Stack LIFO manual berbasis node, tanpa kontainer stack STL. Kapasitas tetap.
class ActionStack {
public:
    static const int kDefaultCapacity = 100;

    explicit ActionStack(int capacity = kDefaultCapacity);
    ~ActionStack();

    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;

    // false bila kapasitas penuh (overflow) atau kapasitas tidak valid.
    bool push(const ActionRecord& record);
    bool pop(ActionRecord& out);
    const ActionRecord* peek() const;

    bool isEmpty() const;
    int size() const;
    int capacity() const;
    void clear();

    // Salinan isi stack dari top (terbaru) ke bawah (terlama).
    std::vector<ActionRecord> snapshotTopDown() const;

private:
    struct StackNode {
        ActionRecord data;
        StackNode* next = nullptr;
    };

    StackNode* top_ = nullptr;
    int size_ = 0;
    int capacity_ = kDefaultCapacity;
};

} // namespace k02
