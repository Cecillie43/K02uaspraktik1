#pragma once

#include "candidate.h"

#include <ostream>
#include <string>

namespace k02 {

struct Node {
    Candidate data;
    Node* next = nullptr;
};

class LinkedList {
public:
    LinkedList() = default;
    ~LinkedList();

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    LinkedList(LinkedList&&) = delete;
    LinkedList& operator=(LinkedList&&) = delete;

    bool insertFront(const Candidate& candidate);
    bool insertBack(const Candidate& candidate);
    bool insertAt(int index, const Candidate& candidate);

    Node* findById(const std::string& id);
    const Node* findById(const std::string& id) const;
    bool containsId(const std::string& id) const;

    bool updateById(const std::string& id, const Candidate& updated);

    bool removeFront();
    bool removeBack();
    bool removeAt(int index);
    bool removeById(const std::string& id);

    void clear();
    int count() const;
    bool empty() const;

    Node* head();
    const Node* head() const;
    Node* tail();
    const Node* tail() const;

    void displayTo(std::ostream& out) const;

    template <typename Fn>
    void forEach(Fn fn) const {
        const Node* current = head_;
        while (current != nullptr) {
            fn(current->data);
            current = current->next;
        }
    }

    template <typename Fn>
    void forEachMutable(Fn fn) {
        Node* current = head_;
        while (current != nullptr) {
            fn(current->data);
            current = current->next;
        }
    }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    int count_ = 0;
};

}
