#include "linked_list.h"

#include <iomanip>

namespace k02 {

LinkedList::~LinkedList() {
    clear();
}

Node* LinkedList::findById(const std::string& id) {
    Node* current = head_;
    while (current != nullptr) {
        if (current->data.id == id) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

const Node* LinkedList::findById(const std::string& id) const {
    const Node* current = head_;
    while (current != nullptr) {
        if (current->data.id == id) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

bool LinkedList::containsId(const std::string& id) const {
    return findById(id) != nullptr;
}

bool LinkedList::insertFront(const Candidate& candidate) {
    if (containsId(candidate.id)) {
        return false;
    }

    Node* node = new Node;
    node->data = candidate;
    node->next = head_;
    head_ = node;
    if (tail_ == nullptr) {
        tail_ = node;
    }
    ++count_;
    return true;
}

bool LinkedList::insertBack(const Candidate& candidate) {
    if (containsId(candidate.id)) {
        return false;
    }

    Node* node = new Node;
    node->data = candidate;
    node->next = nullptr;
    if (tail_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    ++count_;
    return true;
}

bool LinkedList::insertAt(int index, const Candidate& candidate) {
    if (index < 0 || index > count_) {
        return false;
    }
    if (containsId(candidate.id)) {
        return false;
    }
    if (index == 0) {
        return insertFront(candidate);
    }
    if (index == count_) {
        return insertBack(candidate);
    }

    Node* previous = head_;
    for (int i = 0; i < index - 1; ++i) {
        previous = previous->next;
    }

    Node* node = new Node;
    node->data = candidate;
    node->next = previous->next;
    previous->next = node;
    ++count_;
    return true;
}

bool LinkedList::updateById(const std::string& id, const Candidate& updated) {
    Node* node = findById(id);
    if (node == nullptr) {
        return false;
    }

    Candidate copy = updated;
    copy.id = id;
    node->data = copy;
    return true;
}

bool LinkedList::removeFront() {
    if (head_ == nullptr) {
        return false;
    }

    Node* victim = head_;
    head_ = head_->next;
    if (head_ == nullptr) {
        tail_ = nullptr;
    }
    delete victim;
    --count_;
    return true;
}

bool LinkedList::removeBack() {
    if (head_ == nullptr) {
        return false;
    }

    if (head_ == tail_) {
        delete head_;
        head_ = nullptr;
        tail_ = nullptr;
        count_ = 0;
        return true;
    }

    Node* previous = head_;
    while (previous->next != tail_) {
        previous = previous->next;
    }
    delete tail_;
    tail_ = previous;
    tail_->next = nullptr;
    --count_;
    return true;
}

bool LinkedList::removeAt(int index) {
    if (index < 0 || index >= count_) {
        return false;
    }
    if (index == 0) {
        return removeFront();
    }
    if (index == count_ - 1) {
        return removeBack();
    }

    Node* previous = head_;
    for (int i = 0; i < index - 1; ++i) {
        previous = previous->next;
    }
    Node* victim = previous->next;
    previous->next = victim->next;
    delete victim;
    --count_;
    return true;
}

bool LinkedList::removeById(const std::string& id) {
    if (head_ == nullptr) {
        return false;
    }
    if (head_->data.id == id) {
        return removeFront();
    }

    Node* previous = head_;
    while (previous->next != nullptr && previous->next->data.id != id) {
        previous = previous->next;
    }
    if (previous->next == nullptr) {
        return false;
    }

    Node* victim = previous->next;
    previous->next = victim->next;
    if (victim == tail_) {
        tail_ = previous;
    }
    delete victim;
    --count_;
    return true;
}

void LinkedList::clear() {
    Node* current = head_;
    while (current != nullptr) {
        Node* next = current->next;
        delete current;
        current = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    count_ = 0;
}

int LinkedList::count() const {
    return count_;
}

bool LinkedList::empty() const {
    return count_ == 0;
}

Node* LinkedList::head() {
    return head_;
}

const Node* LinkedList::head() const {
    return head_;
}

Node* LinkedList::tail() {
    return tail_;
}

const Node* LinkedList::tail() const {
    return tail_;
}

void LinkedList::displayTo(std::ostream& out) const {
    const std::ios_base::fmtflags flags = out.flags();
    const std::streamsize precision = out.precision();

    out << std::fixed << std::setprecision(2);
    out << "id,nama,daya_watt,durasi_jam,frekuensi,target,realisasi,status\n";
    const Node* current = head_;
    while (current != nullptr) {
        const Candidate& candidate = current->data;
        out << candidate.id << ','
            << candidate.nama << ','
            << candidate.dayaWatt << ','
            << candidate.durasiJamPerHari << ','
            << candidate.frekuensiKaliPerHari << ','
            << candidate.targetPenghematanPersen << ','
            << candidate.realisasiPenghematanPersen << ','
            << statusToString(candidate.status) << '\n';
        current = current->next;
    }

    out.flags(flags);
    out.precision(precision);
}

}
