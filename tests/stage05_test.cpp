#include "algorithms.h"
#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace k02;

namespace {

int checks = 0;
int failures = 0;

void check(bool condition, const std::string& label) {
    ++checks;
    if (!condition) {
        ++failures;
    }
    std::cout << (condition ? "PASS" : "FAIL") << " - " << label << '\n';
}

Candidate makeBase(const std::string& id, const std::string& name) {
    Candidate c;
    c.id = id;
    c.nama = name;
    c.dayaWatt = 100.0;
    c.durasiJamPerHari = 5.0;
    c.frekuensiKaliPerHari = 2.0;
    c.targetPenghematanPersen = 20.0;
    c.realisasiPenghematanPersen = 10.0;
    c.hariPerPeriode = 30;
    c.tarifRpPerKwh = 1500.0;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    c.status = CandidateStatus::Valid;
    return c;
}

std::vector<std::string> rankingIds(const std::vector<RankedEntry>& ranking) {
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        ids.push_back(ranking[i].candidate.id);
    }
    return ids;
}

void testSelectionSortEmpty() {
    std::vector<RankedEntry> arr;
    selectionSortRanking(arr, nullptr);
    check(arr.empty(), "sort kosong: tidak crash, hasil kosong");
}

void testSelectionSortSingle() {
    std::vector<RankedEntry> arr;
    RankedEntry e;
    e.candidate = makeBase("1", "Satu");
    e.candidate.skorAkhir = 70.0;
    e.candidate.m1 = 60.0;
    arr.push_back(e);
    selectionSortRanking(arr, nullptr);
    check(arr.size() == 1 && arr[0].candidate.id == "1", "sort satu elemen: tetap sama");
}

void testSelectionSortReverse() {
    std::vector<RankedEntry> arr;
    const double scores[5] = {10.0, 20.0, 30.0, 40.0, 50.0};
    for (int i = 0; i < 5; ++i) {
        RankedEntry e;
        e.candidate = makeBase(std::to_string(i + 1), "N" + std::to_string(i + 1));
        e.candidate.skorAkhir = scores[i];
        e.candidate.m1 = scores[i];
        arr.push_back(e);
    }
    selectionSortRanking(arr, nullptr);
    check(rankingIds(arr) == std::vector<std::string>({"5", "4", "3", "2", "1"}),
          "sort urutan terbalik: descending by skor");
}

void testSelectionSortTieBreak() {
    // Kasus seri: skor sama -> M1 desc; skor & M1 sama -> ID asc.
    std::vector<RankedEntry> arr;

    RankedEntry a; a.candidate = makeBase("10", "A"); a.candidate.skorAkhir = 80.0; a.candidate.m1 = 70.0; arr.push_back(a);
    RankedEntry b; b.candidate = makeBase("2",  "B"); b.candidate.skorAkhir = 80.0; b.candidate.m1 = 90.0; arr.push_back(b);
    RankedEntry c; c.candidate = makeBase("3",  "C"); c.candidate.skorAkhir = 90.0; c.candidate.m1 = 10.0; arr.push_back(c);
    RankedEntry d; d.candidate = makeBase("1",  "D"); d.candidate.skorAkhir = 80.0; d.candidate.m1 = 90.0; arr.push_back(d);
    RankedEntry e; e.candidate = makeBase("7",  "E"); e.candidate.skorAkhir = 80.0; e.candidate.m1 = 70.0; arr.push_back(e);

    selectionSortRanking(arr, nullptr);
    // skor 90 dulu (id3). lalu skor 80 m1 90 -> id 1,2 (id asc). lalu skor 80 m1 70 -> id 7,10.
    check(rankingIds(arr) == std::vector<std::string>({"3", "1", "2", "7", "10"}),
          "sort tie-break: skor desc, M1 desc, ID asc (numeric)");

    // Pastikan seluruh record tertukar (bukan hanya id/score) - nama ikut pindah.
    check(arr[1].candidate.nama == "D" && arr[2].candidate.nama == "B",
          "sort tie-break: seluruh record ikut tertukar");
}

void testLinearSearchEmpty() {
    LinkedList list;
    CallTrace trace;
    const Node* byId = linearSearchById(list, "1", &trace);
    std::vector<const Node*> byName = linearSearchByName(list, "lampu", &trace);
    check(byId == nullptr, "search kosong: ID tidak ditemukan");
    check(byName.empty(), "search kosong: nama tidak ditemukan");
}

void testLinearSearchFoundNotFound() {
    LinkedList list;
    list.insertBack(makeBase("1", "Lampu LED Zona-01"));
    list.insertBack(makeBase("2", "AC Split Zona-02"));
    list.insertBack(makeBase("3", "Kipas Angin Zona-03"));

    const Node* found = linearSearchById(list, "2", nullptr);
    const Node* notFound = linearSearchById(list, "99", nullptr);
    check(found != nullptr && found->data.nama == "AC Split Zona-02", "search ID: ditemukan");
    check(notFound == nullptr, "search ID: tidak ditemukan");

    std::vector<const Node*> lamps = linearSearchByName(list, "lampu", nullptr);
    std::vector<const Node*> zona = linearSearchByName(list, "ZONA", nullptr); // case-insensitive
    std::vector<const Node*> none = linearSearchByName(list, "mesin cuci", nullptr);
    check(lamps.size() == 1 && lamps[0]->data.id == "1", "search nama: substring case-insensitive");
    check(zona.size() == 3, "search nama: mengembalikan semua yang cocok");
    check(none.empty(), "search nama: tidak ditemukan");
}

void testCallStackTrace() {
    LinkedList list;
    list.insertBack(makeBase("1", "Lampu LED Zona-01"));
    list.insertBack(makeBase("2", "AC Split Zona-02"));

    ScoreParams params;
    params.hariPerPeriode = 30;
    params.tarifRpPerKwh = 1500.0;
    ScoreResult result;
    CallTrace trace;

    std::vector<RankedEntry> ranking = showRanking(list, params, result, &trace);

    check(!ranking.empty(), "call stack: ranking dihasilkan");
    bool hasShow = false, hasBuild = false, hasSort = false;
    bool showBeforeBuild = false, buildBeforeSort = false, sortExitBeforeBuildExit = false;
    int showEnter = -1, buildEnter = -1, sortEnter = -1, sortExit = -1, buildExit = -1, showExit = -1;
    for (std::size_t i = 0; i < trace.events.size(); ++i) {
        const std::string& ev = trace.events[i];
        if (ev == "ENTER showRanking") { hasShow = true; showEnter = static_cast<int>(i); }
        if (ev == "ENTER buildRanking") { hasBuild = true; buildEnter = static_cast<int>(i); }
        if (ev == "ENTER selectionSortRanking") { hasSort = true; sortEnter = static_cast<int>(i); }
        if (ev == "EXIT  selectionSortRanking") { sortExit = static_cast<int>(i); }
        if (ev == "EXIT  buildRanking") { buildExit = static_cast<int>(i); }
        if (ev == "EXIT  showRanking") { showExit = static_cast<int>(i); }
    }
    showBeforeBuild = (showEnter >= 0 && buildEnter > showEnter);
    buildBeforeSort = (buildEnter >= 0 && sortEnter > buildEnter);
    sortExitBeforeBuildExit = (sortExit >= 0 && buildExit > sortExit && showExit > buildExit);
    check(hasShow && hasBuild && hasSort, "call stack: ada ENTER show/build/sort");
    check(showBeforeBuild && buildBeforeSort && sortExitBeforeBuildExit,
          "call stack: urutan masuk/keluar sesuai nested call");

    std::cout << "INFO call trace:\n";
    for (std::size_t i = 0; i < trace.events.size(); ++i) {
        std::cout << "  " << trace.events[i] << "\n";
    }
}

void testRealDatasetRankingAndSearch() {
    LinkedList list;
    const CsvLoadResult load = loadCandidatesFromCsv("data/dataset_synthetic.csv", list);
    check(!load.fatal && load.loaded == 30 && load.skipped == 0, "dataset: 30 record termuat");

    ScoreParams params;
    params.hariPerPeriode = 30;
    params.tarifRpPerKwh = 1500.0;
    ScoreResult scoreResult;
    CallTrace trace;
    std::vector<RankedEntry> ranking = showRanking(list, params, scoreResult, &trace);

    check(scoreResult.validCount == 30, "dataset: 30 VALID dihitung");
    check(ranking.size() == 30, "dataset: ranking berisi 30 record VALID");

    bool sorted = true;
    bool tie23before24 = false;
    bool found23 = false, found24 = false;
    for (std::size_t i = 0; i + 1 < ranking.size(); ++i) {
        if (lebihPrioritas(ranking[i + 1], ranking[i])) {
            sorted = false;
        }
    }
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        if (ranking[i].candidate.id == "23") found23 = true;
        if (ranking[i].candidate.id == "24") found24 = true;
        if (ranking[i].candidate.id == "23" && i + 1 < ranking.size()
            && ranking[i + 1].candidate.id == "24") {
            // Hanya berlaku jika benar-benar tie pada skor & M1; kita verifikasi kondisi tie.
            const Candidate& a = ranking[i].candidate;
            const Candidate& b = ranking[i + 1].candidate;
            if (a.skorAkhir == b.skorAkhir && a.m1 == b.m1) {
                tie23before24 = true;
            }
        }
    }
    // fallback: locate positions
    int pos23 = -1, pos24 = -1;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        if (ranking[i].candidate.id == "23") pos23 = static_cast<int>(i);
        if (ranking[i].candidate.id == "24") pos24 = static_cast<int>(i);
    }
    if (pos23 >= 0 && pos24 >= 0) {
        const Candidate& a = ranking[static_cast<std::size_t>(pos23)].candidate;
        const Candidate& b = ranking[static_cast<std::size_t>(pos24)].candidate;
        if (a.skorAkhir == b.skorAkhir && a.m1 == b.m1 && pos23 < pos24) {
            tie23before24 = true;
        }
    }

    check(sorted, "dataset: urutan ranking sesuai comparator");
    check(found23 && found24, "dataset: ID 23 dan 24 ada");
    check(tie23before24, "dataset: tie 23/24 -> ID 23 sebelum 24");

    // Tampilkan 5 teratas (ringkas) untuk bukti
    std::cout << "INFO top 5 ranking (ID, S, M1):\n";
    for (std::size_t i = 0; i < ranking.size() && i < 5; ++i) {
        const Candidate& c = ranking[i].candidate;
        std::cout << "  " << (i + 1) << ". ID=" << c.id
                  << " S=" << c.skorAkhir << " M1=" << c.m1 << " M2=" << c.m2 << "\n";
    }
    // Tampilkan posisi tie 23/24
    if (pos23 >= 0 && pos24 >= 0) {
        const Candidate& c23 = ranking[static_cast<std::size_t>(pos23)].candidate;
        const Candidate& c24 = ranking[static_cast<std::size_t>(pos24)].candidate;
        std::cout << "INFO tie case: pos23=" << (pos23 + 1) << " pos24=" << (pos24 + 1)
                  << " S23=" << c23.skorAkhir << " S24=" << c24.skorAkhir
                  << " M123=" << c23.m1 << " M124=" << c24.m1 << "\n";
    }

    const Node* id23 = linearSearchById(list, "23", nullptr);
    const Node* idMissing = linearSearchById(list, "999", nullptr);
    std::vector<const Node*> kulkas = linearSearchByName(list, "kulkas", nullptr);
    std::vector<const Node*> none = linearSearchByName(list, "tidak-ada-nama", nullptr);

    check(id23 != nullptr && id23->data.id == "23", "dataset: search ID 23 ditemukan");
    check(idMissing == nullptr, "dataset: search ID 999 tidak ditemukan");
    check(!kulkas.empty(), "dataset: search nama 'kulkas' ditemukan");
    check(none.empty(), "dataset: search nama tidak ada -> kosong");

    // Verifikasi domain search relevan: ID 30 (edge case kecil) dapat ditemukan
    const Node* id30 = linearSearchById(list, "30", nullptr);
    check(id30 != nullptr && id30->data.nama.find("Lampu LED") != std::string::npos,
          "dataset: search ID 30 (edge case) ditemukan");
}

} // namespace

int main() {
    testSelectionSortEmpty();
    testSelectionSortSingle();
    testSelectionSortReverse();
    testSelectionSortTieBreak();
    testLinearSearchEmpty();
    testLinearSearchFoundNotFound();
    testCallStackTrace();
    testRealDatasetRankingAndSearch();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures << " -> "
              << (failures == 0 ? "PASS" : "FAIL") << '\n';
    return failures == 0 ? 0 : 1;
}
