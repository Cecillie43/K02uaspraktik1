#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

using namespace k02;

namespace {

Candidate makeRecord(const std::string& id, double durasi, double daya) {
    Candidate c;
    c.id = id;
    c.nama = "Uji Zona-99";
    c.dayaWatt = daya;
    c.durasiJamPerHari = durasi;
    c.frekuensiKaliPerHari = 2.0;
    c.targetPenghematanPersen = 20.0;
    c.realisasiPenghematanPersen = 10.0;
    c.hariPerPeriode = 30;
    c.tarifRpPerKwh = 1500.0;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    return c;
}

} // namespace

int main() {
    LinkedList list;
    const CsvLoadResult load = loadCandidatesFromCsv("data/dataset_synthetic.csv", list);
    if (load.fatal || load.loaded != 30) {
        std::cout << "LOAD_FAIL loaded=" << load.loaded << " skipped=" << load.skipped << '\n';
        return 1;
    }

    const ScoreResult result = calculateScores(list, ScoreParams{});
    if (result.validCount != 30) {
        std::cout << "VALIDATE_FAIL valid=" << result.validCount << '\n';
        return 1;
    }

    const char* const ids[] = {"1", "17", "23", "29", "30"};
    std::cout << std::fixed << std::setprecision(6);
    for (int i = 0; i < 5; ++i) {
        const Node* node = list.findById(ids[i]);
        if (node == nullptr) {
            std::cout << "MISSING " << ids[i] << '\n';
            return 1;
        }
        std::cout << "VEC " << node->data.id << ' '
                  << node->data.m1 << ' '
                  << node->data.m2 << ' '
                  << node->data.skorAkhir << '\n';
    }

    Candidate incomplete = makeRecord("901", 2.0, 100.0);
    incomplete.durasiJamPerHari = std::numeric_limits<double>::quiet_NaN();
    std::string reason;
    const CandidateStatus incompleteStatus = validateCandidate(incomplete, reason);
    std::cout << "STATUS INCOMPLETE " << statusToString(incompleteStatus) << '\n';

    Candidate invalid = makeRecord("902", 2.0, 0.0);
    const CandidateStatus invalidStatus = validateCandidate(invalid, reason);
    std::cout << "STATUS INVALID " << statusToString(invalidStatus) << '\n';

    return 0;
}
