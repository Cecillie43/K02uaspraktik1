#include "algorithms.h"

#include <cctype>

namespace k02 {

void CallTrace::enter(const std::string& name) {
    if (enabled) {
        events.push_back("ENTER " + name);
    }
}

void CallTrace::exit(const std::string& name) {
    if (enabled) {
        events.push_back("EXIT  " + name);
    }
}

std::string toLowerAscii(const std::string& text) {
    std::string out = text;
    for (std::size_t i = 0; i < out.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(out[i]);
        if (ch >= 'A' && ch <= 'Z') {
            out[i] = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return out;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    const std::string h = toLowerAscii(haystack);
    const std::string n = toLowerAscii(needle);
    if (n.empty()) {
        return true;
    }
    return h.find(n) != std::string::npos;
}

bool parseIdNumeric(const std::string& id, long& value) {
    if (id.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < id.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(id[i]))) {
            return false;
        }
    }
    // manual parse to avoid exceptions as control flow
    long result = 0;
    for (std::size_t i = 0; i < id.size(); ++i) {
        result = (result * 10) + (id[i] - '0');
    }
    value = result;
    return true;
}

bool lebihPrioritas(const RankedEntry& a, const RankedEntry& b) {
    // 1) skor akhir desc
    if (a.candidate.skorAkhir != b.candidate.skorAkhir) {
        return a.candidate.skorAkhir > b.candidate.skorAkhir;
    }
    // 2) M1 desc (sesuai instruksi tahap 05)
    if (a.candidate.m1 != b.candidate.m1) {
        return a.candidate.m1 > b.candidate.m1;
    }
    // 3) ID naik (numeric-aware untuk id numerik, fallback lexicographic)
    long idA = 0;
    long idB = 0;
    const bool numA = parseIdNumeric(a.candidate.id, idA);
    const bool numB = parseIdNumeric(b.candidate.id, idB);
    if (numA && numB) {
        if (idA != idB) {
            return idA < idB;
        }
    } else {
        if (a.candidate.id != b.candidate.id) {
            return a.candidate.id < b.candidate.id;
        }
    }
    return false;
}

void selectionSortRanking(std::vector<RankedEntry>& arr, CallTrace* trace) {
    if (trace != nullptr) {
        trace->enter("selectionSortRanking");
    }

    const int n = static_cast<int>(arr.size());
    for (int i = 0; i < n - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < n; ++j) {
            if (lebihPrioritas(arr[static_cast<std::size_t>(j)], arr[static_cast<std::size_t>(best)])) {
                best = j;
            }
        }
        if (best != i) {
            // Tukar seluruh record (swap elemen RankedEntry/Candidate).
            RankedEntry temp = arr[static_cast<std::size_t>(i)];
            arr[static_cast<std::size_t>(i)] = arr[static_cast<std::size_t>(best)];
            arr[static_cast<std::size_t>(best)] = temp;
        }
    }

    if (trace != nullptr) {
        trace->exit("selectionSortRanking");
    }
}

const Node* linearSearchById(const LinkedList& list, const std::string& id, CallTrace* trace) {
    if (trace != nullptr) {
        trace->enter("linearSearchById");
    }

    const Node* current = list.head();
    while (current != nullptr) {
        if (current->data.id == id) {
            if (trace != nullptr) {
                trace->exit("linearSearchById");
            }
            return current;
        }
        current = current->next;
    }

    if (trace != nullptr) {
        trace->exit("linearSearchById");
    }
    return nullptr;
}

Node* linearSearchByIdMutable(LinkedList& list, const std::string& id, CallTrace* trace) {
    if (trace != nullptr) {
        trace->enter("linearSearchByIdMutable");
    }

    Node* current = list.head();
    while (current != nullptr) {
        if (current->data.id == id) {
            if (trace != nullptr) {
                trace->exit("linearSearchByIdMutable");
            }
            return current;
        }
        current = current->next;
    }

    if (trace != nullptr) {
        trace->exit("linearSearchByIdMutable");
    }
    return nullptr;
}

std::vector<const Node*> linearSearchByName(const LinkedList& list, const std::string& key, CallTrace* trace) {
    if (trace != nullptr) {
        trace->enter("linearSearchByName");
    }

    std::vector<const Node*> results;
    const Node* current = list.head();
    while (current != nullptr) {
        if (containsIgnoreCase(current->data.nama, key)) {
            results.push_back(current);
        }
        current = current->next;
    }

    if (trace != nullptr) {
        trace->exit("linearSearchByName");
    }
    return results;
}

std::vector<RankedEntry> buildRanking(LinkedList& list, const ScoreParams& params,
                                      ScoreResult& scoreResult, CallTrace* trace) {
    if (trace != nullptr) {
        trace->enter("buildRanking");
    }

    // Call stack nyata: buildRanking() memanggil calculateScores().
    scoreResult = calculateScores(list, params);

    std::vector<RankedEntry> ranking;
    const Node* current = list.head();
    while (current != nullptr) {
        if (current->data.status == CandidateStatus::Valid) {
            RankedEntry entry;
            entry.candidate = current->data; // salin seluruh record
            ranking.push_back(entry);
        }
        current = current->next;
    }

    selectionSortRanking(ranking, trace);

    if (trace != nullptr) {
        trace->exit("buildRanking");
    }
    return ranking;
}

std::vector<RankedEntry> showRanking(LinkedList& list, const ScoreParams& params,
                                     ScoreResult& scoreResult, CallTrace* trace) {
    if (trace != nullptr) {
        trace->enter("showRanking");
    }

    // Call stack nyata: showRanking() -> buildRanking() -> calculateScores()/selectionSortRanking()
    std::vector<RankedEntry> ranking = buildRanking(list, params, scoreResult, trace);

    if (trace != nullptr) {
        trace->exit("showRanking");
    }
    return ranking;
}

} // namespace k02
