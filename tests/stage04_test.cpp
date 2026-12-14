#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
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

Candidate makeCandidate(const std::string& id,
                        const std::string& name,
                        double power,
                        double duration,
                        double frequency,
                        double target,
                        double realization) {
    Candidate candidate;
    candidate.id = id;
    candidate.nama = name;
    candidate.dayaWatt = power;
    candidate.durasiJamPerHari = duration;
    candidate.frekuensiKaliPerHari = frequency;
    candidate.targetPenghematanPersen = target;
    candidate.realisasiPenghematanPersen = realization;
    candidate.hariPerPeriode = 30;
    candidate.tarifRpPerKwh = 1500.0;
    candidate.dataOrigin = "SYNTHETIC";
    candidate.seed = 42;
    candidate.status = CandidateStatus::Valid;
    return candidate;
}

std::vector<std::string> idsOf(const LinkedList& list) {
    std::vector<std::string> ids;
    list.forEach([&ids](const Candidate& candidate) { ids.push_back(candidate.id); });
    return ids;
}

bool allStatus(const LinkedList& list, CandidateStatus expected) {
    bool result = true;
    list.forEach([&result, expected](const Candidate& candidate) {
        if (candidate.status != expected) {
            result = false;
        }
    });
    return result;
}

bool containsMessage(const std::vector<std::string>& messages, const std::string& needle) {
    for (const std::string& message : messages) {
        if (message.find(needle) != std::string::npos) {
            return true;
        }
    }
    return false;
}

void testEmptyList() {
    LinkedList list;
    check(list.count() == 0, "kosong: count 0");
    check(list.empty(), "kosong: empty true");
    check(list.head() == nullptr, "kosong: head nullptr");
    check(list.tail() == nullptr, "kosong: tail nullptr");
    check(list.findById("X") == nullptr, "kosong: find nullptr");
    check(!list.removeFront() && !list.removeBack(), "kosong: remove front/back gagal");
    check(!list.removeAt(0) && !list.removeById("X"), "kosong: removeAt/removeById gagal");
    check(!list.updateById("X", makeCandidate("X", "X", 10, 1, 1, 10, 5)),
          "kosong: update gagal");
    list.clear();
    check(list.count() == 0 && list.head() == nullptr && list.tail() == nullptr,
          "kosong: clear aman");
}

void testSingleNode() {
    LinkedList list;
    const Candidate a = makeCandidate("A", "Alpha", 100, 2, 1, 10, 5);
    check(list.insertBack(a), "satu: insertBack");
    check(list.count() == 1, "satu: count 1");
    check(list.head() != nullptr && list.tail() == list.head(), "satu: head == tail");
    check(list.head() != nullptr && list.head()->next == nullptr, "satu: next nullptr");
    check(list.findById("A") == list.head(), "satu: findById head");
    check(!list.insertFront(a) && !list.insertBack(a) && !list.insertAt(0, a),
          "satu: duplikat ditolak");

    Candidate updated = a;
    updated.nama = "Alpha-Updated";
    updated.dayaWatt = 120.0;
    check(list.updateById("A", updated), "satu: updateById");
    const Node* updatedNode = list.findById("A");
    check(updatedNode != nullptr && updatedNode->data.nama == "Alpha-Updated"
              && updatedNode->data.dayaWatt == 120.0,
          "satu: update terlihat");
    check(!list.updateById("Z", updated), "satu: update id tidak ada gagal");

    check(list.removeById("A"), "satu: removeById");
    check(list.empty() && list.head() == nullptr && list.tail() == nullptr,
          "satu: kosong setelah removeById");
    check(list.insertBack(a) && list.removeFront(), "satu: insert lalu removeFront");
    check(list.insertBack(a) && list.removeBack(), "satu: insert lalu removeBack");
}

void testManyNodes() {
    LinkedList list;
    const Candidate a = makeCandidate("A", "Alpha", 100, 2, 1, 10, 5);
    const Candidate b = makeCandidate("B", "Beta", 200, 3, 2, 20, 10);
    const Candidate c = makeCandidate("C", "Gamma", 300, 4, 3, 30, 15);

    check(list.insertBack(a) && list.insertBack(b) && list.insertBack(c),
          "banyak: insert 3 node");
    check(idsOf(list) == std::vector<std::string>({"A", "B", "C"}),
          "banyak: traversal urutan A B C");
    check(list.head()->next == list.findById("B"), "banyak: link head -> B");
    check(list.findById("B")->next == list.findById("C"), "banyak: link B -> C");
    check(list.tail() == list.findById("C"), "banyak: tail menunjuk C");

    int traversed = 0;
    for (const Node* node = list.head(); node != nullptr; node = node->next) {
        ++traversed;
    }
    check(traversed == 3, "banyak: traversal 3 node");

    Candidate updated = b;
    updated.nama = "Beta-Updated";
    check(list.updateById("B", updated) && list.findById("B")->data.nama == "Beta-Updated",
          "banyak: update tengah");

    check(list.removeAt(1), "banyak: hapus tengah");
    check(idsOf(list) == std::vector<std::string>({"A", "C"}),
          "banyak: urutan setelah hapus tengah");

    check(list.insertAt(1, b), "banyak: insertAt tengah");
    check(idsOf(list) == std::vector<std::string>({"A", "B", "C"}),
          "banyak: urutan setelah insertAt");

    check(list.insertFront(makeCandidate("D", "Delta", 400, 5, 4, 40, 20)),
          "banyak: insertFront D");
    check(idsOf(list) == std::vector<std::string>({"D", "A", "B", "C"}),
          "banyak: urutan D A B C");

    check(list.removeFront() && list.removeBack(), "banyak: hapus awal dan akhir");
    check(idsOf(list) == std::vector<std::string>({"A", "B"}), "banyak: sisa A B");
}

void testDeleteAllPositions() {
    LinkedList list;
    list.insertBack(makeCandidate("A", "A", 10, 1, 1, 10, 5));
    list.insertBack(makeCandidate("B", "B", 20, 2, 2, 20, 10));
    list.insertBack(makeCandidate("C", "C", 30, 3, 3, 30, 15));
    list.insertBack(makeCandidate("D", "D", 40, 4, 4, 40, 20));
    list.insertBack(makeCandidate("E", "E", 50, 5, 5, 50, 25));

    check(list.removeAt(0), "semua posisi: hapus awal");
    check(list.removeAt(2), "semua posisi: hapus tengah");
    check(list.removeAt(list.count() - 1), "semua posisi: hapus akhir");
    check(idsOf(list) == std::vector<std::string>({"B", "C"}),
          "semua posisi: sisa B C dengan tail tetap benar");
    check(list.tail() != nullptr && list.tail()->data.id == "C",
          "semua posisi: tail menunjuk C");
    check(list.removeById("B") && list.removeById("C"), "semua posisi: hapus sisa via id");
    check(list.empty() && list.head() == nullptr && list.tail() == nullptr,
          "semua posisi: kosong total");
}

void testNotFound() {
    LinkedList list;
    list.insertBack(makeCandidate("A", "A", 10, 1, 1, 10, 5));
    check(list.findById("Z") == nullptr, "tidak ditemukan: find");
    check(!list.updateById("Z", makeCandidate("Z", "Z", 10, 1, 1, 10, 5)),
          "tidak ditemukan: update");
    check(!list.removeById("Z"), "tidak ditemukan: removeById");
    check(!list.removeAt(5) && !list.removeAt(-1), "tidak ditemukan: removeAt di luar indeks");
    check(!list.insertAt(5, makeCandidate("Z", "Z", 10, 1, 1, 10, 5)),
          "tidak ditemukan: insertAt di luar indeks");
    check(list.count() == 1, "tidak ditemukan: list tidak berubah");
}

void testPointerChain() {
    LinkedList list;
    list.insertBack(makeCandidate("A", "A", 10, 1, 1, 10, 5));
    list.insertBack(makeCandidate("B", "B", 20, 2, 2, 20, 10));
    list.insertBack(makeCandidate("C", "C", 30, 3, 3, 30, 15));

    const Node* first = list.head();
    const Node* second = first != nullptr ? first->next : nullptr;
    const Node* third = second != nullptr ? second->next : nullptr;

    check(first != nullptr && second != nullptr && third != nullptr, "alamat: tiga node ada");
    check(first != nullptr && first->next == second && second->next == third
              && third->next == nullptr,
          "alamat: rantai next benar");
    check(list.tail() == third, "alamat: tail menunjuk node ketiga");

    std::cout << "INFO alamat konseptual: head=" << static_cast<const void*>(first)
              << " first.next=" << static_cast<const void*>(second)
              << " second.next=" << static_cast<const void*>(third)
              << " third.next=nullptr\n";
}

void testDisplayAndValidation() {
    LinkedList list;
    list.insertBack(makeCandidate("A", "Alpha", 10, 1, 1, 10, 5));
    std::ostringstream out;
    list.displayTo(out);
    check(out.str().find("Alpha") != std::string::npos, "display: memuat nama");
    check(out.str().find("VALID") != std::string::npos, "display: memuat status");

    std::string reason;
    Candidate candidate = makeCandidate("A", "A", 10, 1, 1, 10, 5);
    check(validateCandidate(candidate, reason) == CandidateStatus::Valid && reason.empty(),
          "validasi: record valid");

    Candidate missing = candidate;
    missing.dayaWatt = std::numeric_limits<double>::quiet_NaN();
    check(validateCandidate(missing, reason) == CandidateStatus::DataIncomplete,
          "validasi: kosong -> DATA_INCOMPLETE");

    Candidate invalid = candidate;
    invalid.dayaWatt = -1.0;
    check(validateCandidate(invalid, reason) == CandidateStatus::Invalid,
          "validasi: di luar rentang -> INVALID");

    Candidate origin = candidate;
    origin.dataOrigin = "REAL";
    check(validateCandidate(origin, reason) == CandidateStatus::Invalid,
          "validasi: data_origin non-SYNTHETIC -> INVALID");
}

void testMainCsv() {
    LinkedList list;
    const CsvLoadResult result = loadCandidatesFromCsv("data/dataset_synthetic.csv", list);
    check(!result.fatal, "csv utama: tidak fatal");
    check(result.loaded == 30, "csv utama: loaded 30");
    check(result.skipped == 0, "csv utama: skipped 0");
    check(result.errors.empty(), "csv utama: tanpa error");
    check(list.count() == 30, "csv utama: linked list 30 node");
    check(list.findById("1") != nullptr && list.findById("30") != nullptr,
          "csv utama: id 1 dan 30 ada");
    check(allStatus(list, CandidateStatus::Valid), "csv utama: semua VALID");

    int traversed = 0;
    for (const Node* node = list.head(); node != nullptr; node = node->next) {
        ++traversed;
    }
    check(traversed == 30, "csv utama: traversal 30 node");
}

void testCsvFixture() {
    LinkedList list;
    const CsvLoadResult result =
        loadCandidatesFromCsv("tests/fixtures/csv_with_bad_rows.csv", list);

    check(!result.fatal, "fixture: tidak fatal");
    check(result.loaded == 3, "fixture: loaded 3 (valid+invalid+incomplete)");
    check(result.skipped == 3, "fixture: skipped 3");
    check(result.errors.size() == 3, "fixture: 3 pesan error");
    check(containsMessage(result.errors, "baris 3"), "fixture: nomor baris 3 dilaporkan");
    check(containsMessage(result.errors, "baris 4"), "fixture: nomor baris 4 dilaporkan");
    check(containsMessage(result.errors, "baris 5"), "fixture: nomor baris 5 dilaporkan");

    check(list.findById("901") == nullptr && list.findById("902") == nullptr,
          "fixture: baris gagal parse tidak dimasukkan");

    const Node* valid = list.findById("900");
    const Node* invalid = list.findById("903");
    const Node* incomplete = list.findById("904");

    check(valid != nullptr && valid->data.status == CandidateStatus::Valid,
          "fixture: id 900 VALID");
    check(invalid != nullptr && invalid->data.status == CandidateStatus::Invalid,
          "fixture: id 903 INVALID (di luar rentang)");
    check(incomplete != nullptr && incomplete->data.status == CandidateStatus::DataIncomplete,
          "fixture: id 904 DATA_INCOMPLETE");
    check(incomplete != nullptr && std::isnan(incomplete->data.dayaWatt),
          "fixture: field kosong disimpan NaN bukan 0");
    check(list.count() == 3, "fixture: list berisi 3 node");
}

}

int main() {
    testEmptyList();
    testSingleNode();
    testManyNodes();
    testDeleteAllPositions();
    testNotFound();
    testPointerChain();
    testDisplayAndValidation();
    testMainCsv();
    testCsvFixture();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures << " -> "
              << (failures == 0 ? "PASS" : "FAIL") << '\n';
    return failures == 0 ? 0 : 1;
}
