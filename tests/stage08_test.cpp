#include "algorithms.h"
#include "app.h"
#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"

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

bool near(double a, double b, double eps = 1e-9) {
    return std::fabs(a - b) <= eps;
}

Candidate makeValid(const std::string& id, const std::string& name,
                    double daya, double durasi, double frek,
                    double target, double realisasi) {
    Candidate c;
    c.id = id;
    c.nama = name;
    c.dayaWatt = daya;
    c.durasiJamPerHari = durasi;
    c.frekuensiKaliPerHari = frek;
    c.targetPenghematanPersen = target;
    c.realisasiPenghematanPersen = realisasi;
    c.hariPerPeriode = 30;
    c.tarifRpPerKwh = 1500.0;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    c.status = CandidateStatus::Valid;
    return c;
}

bool containsText(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

void testParser() {
    double d = 0.0;
    check(parseDoubleStrict("3.14", d) && near(d, 3.14), "parser: double valid 3.14");
    check(parseDoubleStrict(" 1500 ", d) && near(d, 1500.0), "parser: double trim spasi");
    check(!parseDoubleStrict("", d), "parser: double kosong ditolak");
    check(!parseDoubleStrict("abc", d), "parser: double nonangka ditolak");
    check(!parseDoubleStrict("1.2.3", d), "parser: double format ganda ditolak");

    int i = 0;
    check(parseIntStrict("-1", i) && i == -1, "parser: int -1 valid");
    check(parseIntStrict(" 42 ", i) && i == 42, "parser: int trim spasi");
    check(!parseIntStrict("1.5", i), "parser: int desimal ditolak");
    check(!parseIntStrict("abc", i), "parser: int nonangka ditolak");
    check(!parseIntStrict("99999999999999999999", i), "parser: int overflow ditolak");
}

void testEndToEndDataset() {
    AppState state;
    std::string message;
    const bool loaded = loadCandidatesCsvTransactional(state.datasetPath, state, message);
    check(loaded, "dataset: muat 30 record dari " + state.datasetPath);
    check(state.list.count() == 30, "dataset: jumlah record = 30");
    check(containsText(message, "30 record"), "dataset: pesan load memuat '30 record'");

    const ScoreResult result = calculateScores(state.list, state.params);
    check(result.validCount == 30, "dataset: semua 30 record VALID");
    check(result.incompleteCount == 0, "dataset: tidak ada DATA_INCOMPLETE");
    check(result.invalidCount == 0, "dataset: tidak ada INVALID");

    bool formulaOk = true;
    bool m1Ok = true;
    bool m2Ok = true;
    std::size_t scored = 0;
    state.list.forEach([&](const Candidate& c) {
        if (c.status != CandidateStatus::Valid) {
            return;
        }
        ++scored;
        if (!near(c.skorAkhir, 0.50 * c.m1 + 0.50 * c.m2)) {
            formulaOk = false;
        }
        if (!near(c.m1, 0.35 * c.skorDaya + 0.40 * c.skorDurasi + 0.25 * c.skorFrekuensi)) {
            m1Ok = false;
        }
        if (!near(c.m2, 0.40 * c.skorPotensi + 0.35 * c.skorGap + 0.25 * c.skorBiaya)) {
            m2Ok = false;
        }
    });
    check(scored == 30, "dataset: 30 record mendapat skor");
    check(formulaOk, "dataset: S = 0.50*M1 + 0.50*M2 untuk semua record");
    check(m1Ok, "dataset: M1 = 0.35*daya + 0.40*durasi + 0.25*frekuensi");
    check(m2Ok, "dataset: M2 = 0.40*potensi + 0.35*gap + 0.25*biaya");

    ScoreResult rankResult;
    const std::vector<RankedEntry> ranking = showRanking(state.list, state.params, rankResult);
    check(ranking.size() == 30, "ranking: 30 record VALID diranking");
    bool orderOk = true;
    bool allValid = true;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        if (ranking[i].candidate.status != CandidateStatus::Valid) {
            allValid = false;
        }
        if (i + 1 < ranking.size() && lebihPrioritas(ranking[i + 1], ranking[i])) {
            orderOk = false;
        }
    }
    check(allValid, "ranking: hanya record VALID yang masuk");
    check(orderOk, "ranking: urutan tidak menurun (Selection Sort)");

    const Node* found = linearSearchById(state.list, "1");
    check(found != nullptr && found->data.id == "1", "search: ID 1 ditemukan");
    check(linearSearchById(state.list, "9999") == nullptr, "search: ID 9999 tidak ditemukan");
    check(!linearSearchByName(state.list, "lampu").empty(), "search: nama memuat 'lampu' ditemukan");
}

void testExclusionFromRanking() {
    LinkedList list;
    list.insertBack(makeValid("V1", "Valid Satu", 100.0, 2.0, 1.0, 20.0, 10.0));
    list.insertBack(makeValid("V2", "Valid Dua", 200.0, 4.0, 2.0, 30.0, 25.0));
    list.insertBack(makeValid("V3", "Valid Tiga", 300.0, 1.0, 3.0, 10.0, 5.0));

    Candidate incomplete = makeValid("INC", "Data Kurang", 150.0, 3.0, 1.0, 20.0, 10.0);
    incomplete.dayaWatt = std::numeric_limits<double>::quiet_NaN();
    list.insertBack(incomplete);

    Candidate invalid = makeValid("BAD", "Data Salah", 0.0, 3.0, 1.0, 20.0, 10.0);
    list.insertBack(invalid);

    ScoreResult result;
    const std::vector<RankedEntry> ranking = showRanking(list, ScoreParams{}, result);
    check(result.validCount == 3, "exclusion: validCount = 3");
    check(result.incompleteCount == 1, "exclusion: incompleteCount = 1");
    check(result.invalidCount == 1, "exclusion: invalidCount = 1");
    check(ranking.size() == 3, "exclusion: ranking hanya 3 record VALID");

    bool noInc = true;
    bool noBad = true;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        if (ranking[i].candidate.id == "INC") noInc = false;
        if (ranking[i].candidate.id == "BAD") noBad = false;
    }
    check(noInc, "exclusion: DATA_INCOMPLETE tidak masuk ranking");
    check(noBad, "exclusion: INVALID tidak masuk ranking");

    const Node* incNode = list.findById("INC");
    const Node* badNode = list.findById("BAD");
    check(incNode != nullptr && !incNode->data.alasan.empty(),
          "exclusion: alasan DATA_INCOMPLETE dicatat");
    check(badNode != nullptr && !badNode->data.alasan.empty(),
          "exclusion: alasan INVALID dicatat");

    std::ostringstream out;
    printRankingTable(ranking, result, out);
    check(containsText(out.str(), "DATA_INCOMPLETE"),
          "exclusion: laporan ranking menjelaskan DATA_INCOMPLETE");
    check(containsText(out.str(), "INVALID"),
          "exclusion: laporan ranking menjelaskan INVALID");
}

void testCrud() {
    AppState state;
    std::string message;

    const Candidate candidate = makeValid("101", "Peralatan Uji", 100.0, 2.0, 1.0, 20.0, 10.0);
    check(addCandidateFromInput(state, candidate, message), "CRUD: tambah record 101");
    check(state.list.count() == 1, "CRUD: count = 1 setelah tambah");
    check(!addCandidateFromInput(state, candidate, message), "CRUD: duplikat ID ditolak");

    Candidate updated = candidate;
    updated.nama = "Peralatan Uji Baru";
    updated.dayaWatt = 250.0;
    check(updateCandidateFromInput(state, "101", updated, message), "CRUD: ubah record 101");
    const Node* node = state.list.findById("101");
    check(node != nullptr && node->data.nama == "Peralatan Uji Baru",
          "CRUD: nama berubah setelah update");
    check(node != nullptr && near(node->data.dayaWatt, 250.0),
          "CRUD: daya berubah setelah update");
    check(!state.hasScores || state.hasScores == false,
          "CRUD: flag skor menjadi tidak segar setelah update");

    check(removeCandidateById(state, "101", message), "CRUD: hapus record 101");
    check(state.list.empty(), "CRUD: list kosong setelah hapus");
    check(!removeCandidateById(state, "101", message), "CRUD: hapus ID tidak ada ditolak");
    check(!updateCandidateFromInput(state, "tidak-ada", candidate, message),
          "CRUD: update ID tidak ada ditolak");
}

void testSaveLoadTransactional() {
    AppState state;
    std::string message;
    check(loadCandidatesCsvTransactional(state.datasetPath, state, message),
          "file: muat dataset untuk round-trip");

    const std::string path = "/tmp/opencode/k02_stage08_roundtrip.csv";
    check(saveCandidatesCsv(state.list, path, message), "file: simpan CSV round-trip");
    check(containsText(message, "30 record"), "file: pesan simpan 30 record");

    AppState reloaded;
    check(loadCandidatesCsvTransactional(path, reloaded, message),
          "file: muat ulang CSV round-trip");
    check(reloaded.list.count() == 30, "file: round-trip jumlah record = 30");

    const Node* original = state.list.findById("1");
    const Node* copy = reloaded.list.findById("1");
    check(original != nullptr && copy != nullptr, "file: record ID 1 ada di kedua list");
    check(original != nullptr && copy != nullptr && original->data.nama == copy->data.nama,
          "file: nama record ID 1 sama setelah round-trip");
    check(original != nullptr && copy != nullptr
              && near(original->data.dayaWatt, copy->data.dayaWatt),
          "file: daya record ID 1 sama setelah round-trip");

    AppState guard;
    std::string guardMessage;
    check(addCandidateFromInput(guard,
                                makeValid("777", "Pengaman", 50.0, 1.0, 1.0, 10.0, 5.0),
                                guardMessage),
          "file: siapkan record penjaga");
    check(!loadCandidatesCsvTransactional("/tmp/opencode/tidak_ada_file_k02.csv", guard, message),
          "file: muat file tidak ada mengembalikan gagal");
    check(guard.list.count() == 1 && guard.list.findById("777") != nullptr,
          "file: data aktif tidak berubah saat load gagal (transactional)");
}

void testMenuEmptyAndEof() {
    {
        std::istringstream input("\nabc\n99\n2\n3\n4\n5\n6\n7\n8\n11\n");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: keluar normal dengan pilihan 11");
        check(state.list.empty(), "menu: list tetap kosong pada input aman");
        check(containsText(output.str(), "tidak boleh kosong"),
              "menu: input kosong ditolak dengan pesan");
        check(containsText(output.str(), "harus berupa angka"),
              "menu: pilihan nonangka ditolak");
        check(containsText(output.str(), "di luar rentang"),
              "menu: pilihan di luar rentang ditolak");
        check(containsText(output.str(), "List kosong"),
              "menu: operasi pada list kosong ditangani");
    }

    {
        std::istringstream input("");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: EOF langsung keluar tanpa crash");
        check(containsText(output.str(), "EOF"), "menu: EOF dilaporkan");
    }
}

void testMenuAddValidation() {
    {
        std::istringstream input("1\n201\nPeralatan Menu\nabc\n11\n");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: nonangka field tambah tidak menyebabkan crash");
        check(state.list.empty(), "menu: tambah dengan daya nonangka dibatalkan");
        check(containsText(output.str(), "harus berupa angka"),
              "menu: validasi field angka memberi pesan");
    }

    {
        std::istringstream input(
            "1\n202\nPeralatan Sukses\n100\n2\n1\n20\n10\n30\n1500\n42\n"
            "5\n6\n7\n1\n202\n11\n");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: alur tambah-hitung-ranking-cari-keluar selesai");
        check(state.list.count() == 1, "menu: record hasil tambah tersimpan");
        const Node* node = state.list.findById("202");
        check(node != nullptr && node->data.status == CandidateStatus::Valid,
              "menu: record tambah berstatus VALID");
        check(node != nullptr && near(node->data.skorAkhir, 50.0),
              "menu: max==min pada satu record => S=50");
        check(containsText(output.str(), "Ditemukan 1 record"),
              "menu: pencarian ID setelah tambah menemukan record");
        check(containsText(output.str(), "Rank"), "menu: ranking ditampilkan");
    }
}

} // namespace

int main() {
    testParser();
    testEndToEndDataset();
    testExclusionFromRanking();
    testCrud();
    testSaveLoadTransactional();
    testMenuEmptyAndEof();
    testMenuAddValidation();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures
              << " -> " << (failures == 0 ? "PASS" : "FAIL") << '\n';
    return failures == 0 ? 0 : 1;
}
