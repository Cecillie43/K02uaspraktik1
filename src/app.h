#pragma once

#include "algorithms.h"
#include "linked_list.h"
#include "scoring.h"
#include "stack.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace k02 {

struct AppState {
    LinkedList list;
    ScoreParams params;
    std::string datasetPath = "data/dataset_synthetic.csv";
    std::string savePath = "data/dataset_saved.csv";
    ActionStack undoStack;
    bool hasScores = false;
};

std::string trimText(const std::string& text);
bool parseDoubleStrict(const std::string& text, double& value);
bool parseIntStrict(const std::string& text, int& value);

bool undoLastAction(AppState& state, std::string& message);

bool addCandidateFromInput(AppState& state, const Candidate& candidate, std::string& message);
bool updateCandidateFromInput(AppState& state, const std::string& id,
                              const Candidate& updated, std::string& message);
bool removeCandidateById(AppState& state, const std::string& id, std::string& message);

void printCandidateTable(const LinkedList& list, std::ostream& out);
void printCandidateDetail(const Candidate& candidate, std::ostream& out);
void printScoreBreakdown(const LinkedList& list, const ScoreResult& result, std::ostream& out);
void printRankingTable(const std::vector<RankedEntry>& ranking, const ScoreResult& result,
                       std::ostream& out);

bool saveCandidatesCsv(const LinkedList& list, const std::string& path, std::string& message);
bool loadCandidatesCsvTransactional(const std::string& path, AppState& state, std::string& message);

int runMenu(std::istream& in, std::ostream& out, AppState& state);

} // namespace k02
