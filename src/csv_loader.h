#pragma once

#include "linked_list.h"

#include <string>
#include <vector>

namespace k02 {

struct CsvLoadResult {
    int loaded = 0;
    int skipped = 0;
    bool fatal = false;
    std::string fatalMessage;
    std::vector<std::string> errors;
};

CsvLoadResult loadCandidatesFromCsv(const std::string& path, LinkedList& list);

}
