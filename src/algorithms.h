#pragma once

#include "linked_list.h"
#include "scoring.h"

#include <string>
#include <vector>

namespace k02 {

struct RankedEntry {
    Candidate candidate; // salinan record (seluruh field) untuk ranking
};

struct CallTrace {
    std::vector<std::string> events; // "ENTER <fn>" / "EXIT <fn>"
    bool enabled = true;

    void enter(const std::string& name);
    void exit(const std::string& name);
};

// Selection Sort manual (descending by skorAkhir, tie-break M1 desc, ID asc).
// Menukar seluruh record (swap elemen array).
void selectionSortRanking(std::vector<RankedEntry>& arr, CallTrace* trace = nullptr);

// Comparator ranking K02: true jika a lebih prioritas dari b.
bool lebihPrioritas(const RankedEntry& a, const RankedEntry& b);

// Linear Search manual: cari berdasarkan ID (tepat). Mengembalikan pointer ke node
// di linked list (nullptr jika tidak ditemukan).
const Node* linearSearchById(const LinkedList& list, const std::string& id, CallTrace* trace = nullptr);
Node* linearSearchByIdMutable(LinkedList& list, const std::string& id, CallTrace* trace = nullptr);

// Linear Search manual: cari berdasarkan nama (substring, case-insensitive).
// Mengembalikan vector pointer ke node yang cocok (urutan traversal).
std::vector<const Node*> linearSearchByName(const LinkedList& list, const std::string& key, CallTrace* trace = nullptr);

// Alur fungsi bertingkat nyata (call stack):
// showRanking() -> buildRanking() -> calculateScores() (+ selectionSortRanking)
// Mengembalikan daftar ranking (hanya VALID) yang sudah terurut.
std::vector<RankedEntry> showRanking(LinkedList& list, const ScoreParams& params,
                                     ScoreResult& scoreResult, CallTrace* trace = nullptr);
std::vector<RankedEntry> buildRanking(LinkedList& list, const ScoreParams& params,
                                      ScoreResult& scoreResult, CallTrace* trace = nullptr);

std::string toLowerAscii(const std::string& text);
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);
bool parseIdNumeric(const std::string& id, long& value);

} // namespace k02
