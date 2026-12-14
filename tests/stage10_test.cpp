#include "algorithms.h"
#include "app.h"
#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"
#include "stack.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace k02;

namespace {

int checks = 0;
int failures = 0;

const char* const kHeader =
    "id,nama_peralatan,daya_watt,durasi_jam_per_hari,frekuensi_kali_per_hari,"
    "target_penghematan_persen,realisasi_penghematan_persen,hari_per_periode,"
    "tarif_rp_per_kwh,status,data_origin,seed";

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

bool containsText(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

double nanValue() {
    return std::numeric_limits<double>::quiet_NaN();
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

bool addValid(AppState& state, const std::string& id, const std::string& name,
              double daya, double durasi, double frek, double target, double realisasi) {
    std::string message;
    return addCandidateFromInput(state,
                                 makeValid(id, name, daya, durasi, frek, target, realisasi),
                                 message);
}

ActionRecord makeAction(ActionType type, const std::string& id) {
    ActionRecord record;
    record.type = type;
    record.id = id;
    record.description = actionTypeToString(type) + " " + id;
    return record;
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream output(path);
    output << content;
}

int indexOfEvent(const std::vector<std::string>& events, const std::string& value) {
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (events[i] == value) {
            return static_cast<int>(i);
        }
    }
    return -1;
}


void testCrud() {
    AppState state;
    std::string message;

    check(addValid(state, "1", "Alpha", 100, 2, 1, 20, 10), "crud: tambah record valid");
    check(state.list.count() == 1, "crud: jumlah record 1 setelah tambah");
    check(!addValid(state, "1", "Duplikat", 200, 3, 2, 30, 20),
          "crud: tolak ID duplikat pada tambah");
    check(state.list.count() == 1, "crud: jumlah tetap 1 setelah duplikat ditolak");

    Candidate updated = makeValid("1", "Alpha Baru", 150, 4, 2, 25, 15);
    check(updateCandidateFromInput(state, "1", updated, message), "crud: ubah record by ID");
    const Node* node = state.list.findById("1");
    check(node != nullptr && node->data.nama == "Alpha Baru", "crud: nama berubah setelah update");
    check(node != nullptr && near(node->data.dayaWatt, 150.0), "crud: daya berubah setelah update");
    check(!updateCandidateFromInput(state, "999", updated, message),
          "crud: update ID tidak ditemukan ditolak");

    check(!removeCandidateById(state, "999", message), "crud: hapus ID tidak ditemukan ditolak");
    check(removeCandidateById(state, "1", message), "crud: hapus record by ID");
    check(state.list.empty(), "crud: list kosong setelah hapus");

    Candidate incomplete = makeValid("I1", "", 100, 2, 1, 20, 10);
    check(addCandidateFromInput(state, incomplete, message), "crud: tambah record dengan nama kosong");
    node = state.list.findById("I1");
    check(node != nullptr && node->data.status == CandidateStatus::DataIncomplete,
          "crud: record nama kosong berstatus DATA_INCOMPLETE");

    Candidate invalid = makeValid("X1", "Invalid", 0, 2, 1, 20, 10);
    check(addCandidateFromInput(state, invalid, message), "crud: tambah record daya di luar rentang");
    node = state.list.findById("X1");
    check(node != nullptr && node->data.status == CandidateStatus::Invalid,
          "crud: record daya 0 berstatus INVALID");

    Candidate noId = makeValid("", "Tanpa ID", 100, 2, 1, 20, 10);
    check(!addCandidateFromInput(state, noId, message), "crud: tolak record dengan ID kosong");
}

void testValidationBoundaries() {
    const std::string label = "validasi: ";
    std::string reason;
    Candidate base = makeValid("V", "Valid", 100, 2, 1, 20, 10);
    check(validateCandidate(base, reason) == CandidateStatus::Valid, label + "record dasar valid");

    Candidate c = base;
    c.id.clear();
    check(validateCandidate(c, reason) == CandidateStatus::DataIncomplete, label + "ID kosong = DATA_INCOMPLETE");
    c = base;
    c.nama.clear();
    check(validateCandidate(c, reason) == CandidateStatus::DataIncomplete, label + "nama kosong = DATA_INCOMPLETE");
    c = base;
    c.dataOrigin.clear();
    check(validateCandidate(c, reason) == CandidateStatus::DataIncomplete, label + "data_origin kosong = DATA_INCOMPLETE");
    c = base;
    c.seed = -1;
    check(validateCandidate(c, reason) == CandidateStatus::DataIncomplete, label + "seed tidak diketahui = DATA_INCOMPLETE");
    c = base;
    c.hariPerPeriode = -1;
    check(validateCandidate(c, reason) == CandidateStatus::DataIncomplete, label + "hari tidak diketahui = DATA_INCOMPLETE");
    c = base;
    c.dayaWatt = nanValue();
    check(validateCandidate(c, reason) == CandidateStatus::DataIncomplete, label + "daya NaN = DATA_INCOMPLETE");
    c = base;
    c.dayaWatt = std::numeric_limits<double>::infinity();
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "daya tak hingga = INVALID");

    c = base;
    c.dayaWatt = 1.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "daya batas bawah 1 valid");
    c = base;
    c.dayaWatt = 100000.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "daya batas atas 100000 valid");
    c = base;
    c.dayaWatt = 0.999;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "daya 0.999 invalid");
    c = base;
    c.dayaWatt = 100000.001;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "daya di atas batas invalid");

    c = base;
    c.durasiJamPerHari = 0.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "durasi 0 valid");
    c = base;
    c.durasiJamPerHari = 24.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "durasi 24 valid");
    c = base;
    c.durasiJamPerHari = -0.1;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "durasi negatif invalid");
    c = base;
    c.durasiJamPerHari = 24.1;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "durasi di atas 24 invalid");

    c = base;
    c.frekuensiKaliPerHari = 0.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "frekuensi 0 valid");
    c = base;
    c.frekuensiKaliPerHari = 1000.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "frekuensi 1000 valid");
    c = base;
    c.frekuensiKaliPerHari = 1000.1;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "frekuensi di atas 1000 invalid");

    c = base;
    c.targetPenghematanPersen = 0.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "target 0 valid");
    c = base;
    c.targetPenghematanPersen = 100.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "target 100 valid");
    c = base;
    c.targetPenghematanPersen = 101.0;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "target 101 invalid");
    c = base;
    c.realisasiPenghematanPersen = -1.0;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "realisasi negatif invalid");
    c = base;
    c.realisasiPenghematanPersen = 100.0;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "realisasi 100 valid");

    c = base;
    c.hariPerPeriode = 1;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "hari 1 valid");
    c = base;
    c.hariPerPeriode = 366;
    check(validateCandidate(c, reason) == CandidateStatus::Valid, label + "hari 366 valid");
    c = base;
    c.hariPerPeriode = 367;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "hari 367 invalid");
    c = base;
    c.tarifRpPerKwh = 0.0;
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "tarif 0 invalid");
    c = base;
    c.dataOrigin = "REAL";
    check(validateCandidate(c, reason) == CandidateStatus::Invalid, label + "data_origin non-SYNTHETIC invalid");
}

void testM1M2Controlled() {
    AppState state;
    check(addValid(state, "A", "A", 100, 2, 1, 20, 10), "formula: tambah A");
    check(addValid(state, "B", "B", 200, 4, 2, 30, 20), "formula: tambah B");
    check(addValid(state, "C", "C", 300, 6, 3, 40, 30), "formula: tambah C");

    const ScoreResult result = calculateScores(state.list, state.params);
    check(result.validCount == 3, "formula: 3 record VALID diskor");
    check(result.incompleteCount == 0 && result.invalidCount == 0,
          "formula: tidak ada incomplete/invalid");

    const Node* a = state.list.findById("A");
    const Node* b = state.list.findById("B");
    const Node* cNode = state.list.findById("C");

    check(a != nullptr && near(a->data.skorDaya, 100.0) && near(a->data.skorDurasi, 100.0)
              && near(a->data.skorFrekuensi, 100.0) && near(a->data.m1, 100.0),
          "formula: M1 A = 100 (skor min pada semua COST)");
    check(b != nullptr && near(b->data.skorDaya, 50.0) && near(b->data.skorDurasi, 50.0)
              && near(b->data.skorFrekuensi, 50.0) && near(b->data.m1, 50.0),
          "formula: M1 B = 50 (tengah)");
    check(cNode != nullptr && near(cNode->data.skorDaya, 0.0) && near(cNode->data.skorDurasi, 0.0)
              && near(cNode->data.skorFrekuensi, 0.0) && near(cNode->data.m1, 0.0),
          "formula: M1 C = 0 (skor max pada semua COST)");

    check(a != nullptr && near(a->data.potensiPenghematanKwh, 0.6)
              && near(a->data.kesenjanganTargetPersen, 10.0)
              && near(a->data.biayaEnergiRp, 8100.0),
          "formula: turunan M2 A (potensi 0.6, gap 10, biaya 8100)");
    check(b != nullptr && near(b->data.potensiPenghematanKwh, 4.8)
              && near(b->data.kesenjanganTargetPersen, 10.0)
              && near(b->data.biayaEnergiRp, 28800.0),
          "formula: turunan M2 B (potensi 4.8, gap 10, biaya 28800)");
    check(cNode != nullptr && near(cNode->data.potensiPenghematanKwh, 16.2)
              && near(cNode->data.kesenjanganTargetPersen, 10.0)
              && near(cNode->data.biayaEnergiRp, 56700.0),
          "formula: turunan M2 C (potensi 16.2, gap 10, biaya 56700)");

    check(a != nullptr && near(a->data.m2, 42.5, 1e-6), "formula: M2 A = 42.5");
    check(b != nullptr && near(b->data.m2, 42.62108262108262, 1e-6), "formula: M2 B = 42.6210826211");
    check(cNode != nullptr && near(cNode->data.m2, 57.5, 1e-6), "formula: M2 C = 57.5");

    check(a != nullptr && near(a->data.skorAkhir, 71.25, 1e-6), "formula: S A = 0.5*M1+0.5*M2 = 71.25");
    check(b != nullptr && near(b->data.skorAkhir, 46.31054131054131, 1e-6),
          "formula: S B = 46.3105413105");
    check(cNode != nullptr && near(cNode->data.skorAkhir, 28.75, 1e-6), "formula: S C = 28.75");

    bool formulaConsistent = true;
    state.list.forEach([&formulaConsistent](const Candidate& cand) {
        if (cand.status == CandidateStatus::Valid
            && !near(cand.skorAkhir, 0.50 * cand.m1 + 0.50 * cand.m2, 1e-9)) {
            formulaConsistent = false;
        }
    });
    check(formulaConsistent, "formula: S = 0.50M1 + 0.50M2 konsisten semua record");
}

void testConstantRuleAndEmptyRanking() {
    {
        AppState state;
        check(addValid(state, "X", "X", 100, 2, 1, 20, 10), "konstan: tambah X");
        check(addValid(state, "Y", "Y", 100, 2, 1, 20, 10), "konstan: tambah Y (nilai identik)");
        const ScoreResult result = calculateScores(state.list, state.params);
        check(result.validCount == 2, "konstan: 2 record VALID");
        bool allFifty = true;
        state.list.forEach([&allFifty](const Candidate& cand) {
            if (!near(cand.m1, 50.0) || !near(cand.m2, 50.0) || !near(cand.skorAkhir, 50.0)) {
                allFifty = false;
            }
        });
        check(allFifty, "konstan: max==min => M1=M2=S=50");
        bool noted = false;
        for (std::size_t i = 0; i < result.notes.size(); ++i) {
            if (containsText(result.notes[i], "max==min")) {
                noted = true;
            }
        }
        check(noted, "konstan: catatan max==min dijelaskan");
    }

    {
        AppState state;
        const std::string msg;
        Candidate incomplete = makeValid("N", "N", 100, 2, 1, 20, 10);
        incomplete.durasiJamPerHari = nanValue();
        Candidate invalid = makeValid("I", "I", 0, 2, 1, 20, 10);
        state.list.insertBack(incomplete);
        state.list.insertBack(invalid);
        const ScoreResult result = calculateScores(state.list, state.params);
        check(result.validCount == 0, "kosong-valid: tidak ada record VALID");
        check(result.incompleteCount == 1 && result.invalidCount == 1,
              "kosong-valid: hitungan incomplete/invalid benar");
        bool noted = false;
        for (std::size_t i = 0; i < result.notes.size(); ++i) {
            if (containsText(result.notes[i], "Tidak ada record VALID")) {
                noted = true;
            }
        }
        check(noted, "kosong-valid: catatan tidak ada VALID");
        ScoreResult rankResult;
        const std::vector<RankedEntry> ranking = showRanking(state.list, state.params, rankResult);
        check(ranking.empty(), "kosong-valid: ranking kosong");
    }

    {
        AppState state;
        check(addValid(state, "V", "Valid", 100, 2, 1, 20, 10), "campuran: tambah VALID");
        Candidate incomplete = makeValid("N", "N", 100, 2, 1, 20, 10);
        incomplete.durasiJamPerHari = nanValue();
        Candidate invalid = makeValid("I", "I", 0, 2, 1, 20, 10);
        std::string message;
        addCandidateFromInput(state, incomplete, message);
        addCandidateFromInput(state, invalid, message);
        const ScoreResult result = calculateScores(state.list, state.params);
        check(result.validCount == 1 && result.incompleteCount == 1 && result.invalidCount == 1,
              "campuran: status dihitung VALID=1, incomplete=1, invalid=1");
        const Node* v = state.list.findById("V");
        check(v != nullptr && near(v->data.skorAkhir, 50.0),
              "campuran: satu-satunya VALID memakai aturan max==min (S=50)");
        ScoreResult rankResult;
        const std::vector<RankedEntry> ranking = showRanking(state.list, state.params, rankResult);
        check(ranking.size() == 1 && ranking[0].candidate.id == "V",
              "campuran: hanya VALID masuk ranking");
    }
}

void testSortTieAndSearch() {
    {
        AppState state;
        check(addValid(state, "10", "Sama A", 100, 2, 1, 20, 10), "tie: tambah ID 10");
        check(addValid(state, "2", "Sama B", 100, 2, 1, 20, 10), "tie: tambah ID 2 (nilai identik)");
        ScoreResult result;
        const std::vector<RankedEntry> ranking = showRanking(state.list, state.params, result);
        check(ranking.size() == 2, "tie: ranking berisi 2 record");
        check(ranking.size() == 2 && ranking[0].candidate.id == "2" && ranking[1].candidate.id == "10",
              "tie: tie-break ID numerik naik (2 sebelum 10)");
    }

    {
        std::vector<RankedEntry> emptyRanking;
        selectionSortRanking(emptyRanking);
        check(emptyRanking.empty(), "sort: vector kosong aman");

        std::vector<RankedEntry> single(1);
        single[0].candidate = makeValid("S", "S", 100, 2, 1, 20, 10);
        single[0].candidate.skorAkhir = 10.0;
        selectionSortRanking(single);
        check(single.size() == 1 && single[0].candidate.id == "S", "sort: satu elemen tetap");
    }

    AppState state;
    std::string message;
    check(loadCandidatesCsvTransactional("data/dataset_synthetic.csv", state, message),
          "search: muat dataset 30 record");

    const Node* byId = linearSearchById(state.list, "17");
    check(byId != nullptr && byId->data.nama == "Kulkas Zona-17", "search: ID 17 ditemukan");
    check(linearSearchById(state.list, "999") == nullptr, "search: ID 999 tidak ditemukan");

    const std::vector<const Node*> kulkas = linearSearchByName(state.list, "kulkas");
    check(kulkas.size() == 6, "search: nama 'kulkas' menemukan 6 record");
    const std::vector<const Node*> upper = linearSearchByName(state.list, "KULKAS");
    check(upper.size() == 6, "search: nama case-insensitive 'KULKAS' menemukan 6 record");
    const std::vector<const Node*> none = linearSearchByName(state.list, "tidak-ada");
    check(none.empty(), "search: nama tidak ditemukan menghasilkan 0 record");
}

void testListPointerOperations() {
    LinkedList list;
    check(list.empty() && list.count() == 0, "list: kosong saat dibuat");
    check(!list.removeFront() && !list.removeBack(), "list: hapus pada list kosong ditolak");

    check(list.insertBack(makeValid("1", "Satu", 100, 2, 1, 20, 10)), "list: insertBack 1");
    check(list.insertBack(makeValid("2", "Dua", 200, 3, 2, 25, 15)), "list: insertBack 2");
    check(list.insertFront(makeValid("0", "Nol", 50, 1, 1, 10, 5)), "list: insertFront 0");
    check(list.insertAt(2, makeValid("15", "Satu-Lima", 75, 2, 1, 15, 8)), "list: insertAt(2)");
    check(!list.insertBack(makeValid("1", "Duplicate", 100, 2, 1, 20, 10)),
          "list: insertBack ID duplikat ditolak");
    check(!list.insertAt(-1, makeValid("Z", "Z", 10, 1, 1, 5, 1)), "list: insertAt indeks negatif ditolak");
    check(!list.insertAt(99, makeValid("Z", "Z", 10, 1, 1, 5, 1)), "list: insertAt melebihi count ditolak");
    check(list.count() == 4, "list: count 4 setelah penyisipan");

    std::vector<std::string> order;
    list.forEach([&order](const Candidate& cand) { order.push_back(cand.id); });
    check(order.size() == 4 && order[0] == "0" && order[1] == "1" && order[2] == "15"
              && order[3] == "2",
          "list: urutan traversal 0,1,15,2");

    Node* head = list.head();
    check(head != nullptr && head->data.id == "0", "list: head menunjuk elemen pertama");
    Node* tail = list.tail();
    check(tail != nullptr && tail->data.id == "2", "list: tail menunjuk elemen terakhir");
    check(list.findById("15") != nullptr && list.findById("15")->data.nama == "Satu-Lima",
          "list: findById mengembalikan node yang benar");

    check(list.removeFront(), "list: removeFront");
    check(list.removeBack(), "list: removeBack");
    check(list.count() == 2 && list.head()->data.id == "1", "list: sisa 1,15 setelah hapus depan/belakang");
    check(list.removeAt(1), "list: removeAt(1)");
    check(list.removeById("1"), "list: removeById terakhir");
    check(list.empty() && list.head() == nullptr && list.tail() == nullptr,
          "list: kosong dan head/tail nullptr setelah semua dihapus");
}

void testManualStackAndUndo() {
    ActionStack stack(2);
    check(stack.isEmpty() && stack.size() == 0, "stack: kosong saat dibuat");
    check(stack.peek() == nullptr, "stack: peek kosong nullptr");
    check(stack.push(makeAction(ActionType::Add, "1")), "stack: push 1");
    check(stack.push(makeAction(ActionType::Update, "2")), "stack: push 2");
    check(!stack.push(makeAction(ActionType::Delete, "3")), "stack: push ketiga ditolak overflow");
    check(stack.peek() != nullptr && stack.peek()->id == "2", "stack: peek elemen teratas");
    const std::vector<ActionRecord> snapshot = stack.snapshotTopDown();
    check(snapshot.size() == 2 && snapshot[0].id == "2" && snapshot[1].id == "1",
          "stack: snapshot LIFO 2,1");
    ActionRecord out;
    check(stack.pop(out) && out.id == "2", "stack: pop pertama 2");
    check(stack.pop(out) && out.id == "1", "stack: pop kedua 1");
    check(!stack.pop(out), "stack: pop kosong ditolak");
    stack.push(makeAction(ActionType::Add, "9"));
    stack.clear();
    check(stack.isEmpty(), "stack: clear mengosongkan");

    AppState state;
    std::string message;
    addValid(state, "U", "Undo", 100, 2, 1, 20, 10);
    check(removeCandidateById(state, "U", message), "undo: hapus U");
    check(state.list.findById("U") == nullptr, "undo: U hilang");
    check(undoLastAction(state, message), "undo: undo hapus U (kembalikan delete)");
    check(state.list.findById("U") != nullptr, "undo: U dipulihkan");
    check(undoLastAction(state, message), "undo: undo tambah U (LIFO berikutnya)");
    check(state.list.findById("U") == nullptr, "undo: U terhapus setelah undo ADD");
    check(!undoLastAction(state, message), "undo: stack kosong ditolak");
}

void testSaveLoad() {
    AppState original;
    std::string message;
    check(loadCandidatesCsvTransactional("data/dataset_synthetic.csv", original, message),
          "save/load: muat dataset awal");
    const std::string path = "/tmp/opencode/k02_stage10_roundtrip.csv";
    check(saveCandidatesCsv(original.list, path, message), "save/load: simpan dataset");

    AppState reloaded;
    check(loadCandidatesCsvTransactional(path, reloaded, message), "save/load: muat ulang dataset");
    check(reloaded.list.count() == 30, "save/load: jumlah record tetap 30");

    bool same = true;
    const Node* a = original.list.head();
    const Node* b = reloaded.list.head();
    int compared = 0;
    while (a != nullptr && b != nullptr) {
        if (a->data.id != b->data.id || a->data.nama != b->data.nama
            || a->data.dayaWatt != b->data.dayaWatt
            || a->data.durasiJamPerHari != b->data.durasiJamPerHari
            || a->data.frekuensiKaliPerHari != b->data.frekuensiKaliPerHari
            || a->data.targetPenghematanPersen != b->data.targetPenghematanPersen
            || a->data.realisasiPenghematanPersen != b->data.realisasiPenghematanPersen
            || a->data.hariPerPeriode != b->data.hariPerPeriode
            || a->data.tarifRpPerKwh != b->data.tarifRpPerKwh
            || a->data.status != b->data.status
            || a->data.dataOrigin != b->data.dataOrigin || a->data.seed != b->data.seed) {
            same = false;
        }
        ++compared;
        a = a->next;
        b = b->next;
    }
    check(compared == 30 && same, "save/load: semua field identik setelah round-trip");

    {
        AppState guard;
        addValid(guard, "777", "Penjaga", 100, 2, 1, 20, 10);
        const std::string badPath = "/tmp/opencode/k02_stage10_bad.csv";
        writeFile(badPath, std::string(kHeader) + "\n1,Hanya Nama\n");
        check(!loadCandidatesCsvTransactional(badPath, guard, message),
              "save/load: load file rusak ditolak");
        check(guard.list.count() == 1 && guard.list.findById("777") != nullptr,
              "save/load: data aktif utuh setelah load ditolak");
    }

    {
        AppState guard;
        addValid(guard, "888", "Penjaga", 100, 2, 1, 20, 10);
        check(!loadCandidatesCsvTransactional("/tmp/opencode/k02_stage10_missing.csv", guard, message),
              "save/load: load file tidak ada ditolak");
        check(guard.list.count() == 1, "save/load: data aktif utuh saat file tidak ada");
    }

    check(!saveCandidatesCsv(original.list, "/tmp/opencode/k02_no_dir_stage10/file.csv", message),
          "save/load: simpan ke direktori tidak ada gagal");
}

void testDatasetIntegrity30() {
    AppState state;
    std::string message;
    check(loadCandidatesCsvTransactional("data/dataset_synthetic.csv", state, message),
          "dataset: muat 30 record sintetis");
    check(state.list.count() == 30, "dataset: tepat 30 record");

    bool unique = true;
    const Node* outer = state.list.head();
    while (outer != nullptr) {
        const Node* inner = outer->next;
        while (inner != nullptr) {
            if (inner->data.id == outer->data.id) {
                unique = false;
            }
            inner = inner->next;
        }
        outer = outer->next;
    }
    check(unique, "dataset: seluruh ID unik");

    bool allValid = true;
    bool allSynthetic = true;
    bool allSeed42 = true;
    double minDaya = 1e18, maxDaya = -1e18;
    double minDurasi = 1e18, maxDurasi = -1e18;
    double minFrek = 1e18, maxFrek = -1e18;
    double minTarget = 1e18, maxTarget = -1e18;
    double minRealisasi = 1e18, maxRealisasi = -1e18;
    int id23Pos = -1;
    int id24Pos = -1;
    int position = 0;
    for (const Node* cur = state.list.head(); cur != nullptr; cur = cur->next, ++position) {
        const Candidate& c = cur->data;
        if (c.status != CandidateStatus::Valid) allValid = false;
        if (c.dataOrigin != "SYNTHETIC") allSynthetic = false;
        if (c.seed != 42) allSeed42 = false;
        if (c.dayaWatt < minDaya) minDaya = c.dayaWatt;
        if (c.dayaWatt > maxDaya) maxDaya = c.dayaWatt;
        if (c.durasiJamPerHari < minDurasi) minDurasi = c.durasiJamPerHari;
        if (c.durasiJamPerHari > maxDurasi) maxDurasi = c.durasiJamPerHari;
        if (c.frekuensiKaliPerHari < minFrek) minFrek = c.frekuensiKaliPerHari;
        if (c.frekuensiKaliPerHari > maxFrek) maxFrek = c.frekuensiKaliPerHari;
        if (c.targetPenghematanPersen < minTarget) minTarget = c.targetPenghematanPersen;
        if (c.targetPenghematanPersen > maxTarget) maxTarget = c.targetPenghematanPersen;
        if (c.realisasiPenghematanPersen < minRealisasi) minRealisasi = c.realisasiPenghematanPersen;
        if (c.realisasiPenghematanPersen > maxRealisasi) maxRealisasi = c.realisasiPenghematanPersen;
        if (c.id == "23") id23Pos = position;
        if (c.id == "24") id24Pos = position;
    }
    check(allValid, "dataset: semua record VALID");
    check(allSynthetic, "dataset: semua data_origin SYNTHETIC");
    check(allSeed42, "dataset: semua seed 42 (reproducible)");
    check(near(minDaya, 5.0) && near(maxDaya, 5000.0), "dataset: rentang daya 5..5000 W");
    check(near(minDurasi, 1.0) && near(maxDurasi, 24.0), "dataset: rentang durasi 1..24 jam/hari");
    check(near(minFrek, 1.0) && near(maxFrek, 6.0), "dataset: rentang frekuensi 1..6 kali/hari");
    check(near(minTarget, 5.0) && near(maxTarget, 41.0), "dataset: rentang target 5..41 %");
    check(near(minRealisasi, 0.0) && near(maxRealisasi, 95.0), "dataset: rentang realisasi 0..95 %");
    check(id23Pos >= 0 && id24Pos >= 0, "dataset: ID 23 dan 24 tersedia untuk uji tie");

    const ScoreResult result = calculateScores(state.list, state.params);
    check(result.validCount == 30 && result.incompleteCount == 0 && result.invalidCount == 0,
          "dataset: hitung skor 30 VALID tanpa skip");

    bool relationsOk = true;
    for (const Node* cur = state.list.head(); cur != nullptr; cur = cur->next) {
        const Candidate& c = cur->data;
        const double baseline = (c.dayaWatt / 1000.0) * c.durasiJamPerHari
                                * static_cast<double>(state.params.hariPerPeriode);
        const double setelah = baseline * (1.0 - (c.realisasiPenghematanPersen / 100.0));
        const double potensi = baseline - setelah;
        const double gap = std::fabs(c.targetPenghematanPersen - c.realisasiPenghematanPersen);
        const double biaya = setelah * state.params.tarifRpPerKwh;
        if (!near(c.potensiPenghematanKwh, potensi, 1e-6)
            || !near(c.kesenjanganTargetPersen, gap, 1e-9)
            || !near(c.biayaEnergiRp, biaya, 1e-6)) {
            relationsOk = false;
        }
    }
    check(relationsOk, "dataset: relasi turunan M2 konsisten (potensi/gap/biaya)");

    ScoreResult rankResult;
    const std::vector<RankedEntry> ranking = showRanking(state.list, state.params, rankResult);
    check(ranking.size() == 30, "dataset: ranking berisi 30 record VALID");

    bool ordered = true;
    for (std::size_t i = 0; i + 1 < ranking.size(); ++i) {
        if (!lebihPrioritas(ranking[i], ranking[i + 1])) {
            ordered = false;
        }
    }
    check(ordered, "dataset: ranking terurut non-increasing dengan tie-break");

    int rank23 = -1;
    int rank24 = -1;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        if (ranking[i].candidate.id == "23") rank23 = static_cast<int>(i);
        if (ranking[i].candidate.id == "24") rank24 = static_cast<int>(i);
    }
    check(rank23 >= 0 && rank24 >= 0 && rank23 < rank24,
          "dataset: tie S/M1 identik -> ID 23 sebelum ID 24");

    bool categoriesOk = true;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        const std::string expected = categoryForScore(ranking[i].candidate.skorAkhir);
        if (expected.empty()) {
            categoriesOk = false;
        }
    }
    check(categoriesOk, "dataset: setiap record ranking memiliki kategori eksplisit");
}

void testCategoryAndParsing() {
    check(categoryForScore(100.0) == "Sangat Baik", "kategori: 100 = Sangat Baik");
    check(categoryForScore(80.0) == "Sangat Baik", "kategori: batas 80 = Sangat Baik");
    check(categoryForScore(79.99) == "Baik", "kategori: 79.99 = Baik");
    check(categoryForScore(65.0) == "Baik", "kategori: batas 65 = Baik");
    check(categoryForScore(64.99) == "Cukup", "kategori: 64.99 = Cukup");
    check(categoryForScore(50.0) == "Cukup", "kategori: batas 50 = Cukup");
    check(categoryForScore(49.99) == "Perlu Optimalisasi", "kategori: 49.99 = Perlu Optimalisasi");

    check(trimText("  halo \n") == "halo", "parsing: trimText memangkas spasi");
    check(trimText("   ") == "", "parsing: trimText spasi semua menjadi kosong");

    double d = 0.0;
    check(parseDoubleStrict("12.5", d) && near(d, 12.5), "parsing: double valid");
    check(!parseDoubleStrict("12.5x", d), "parsing: double dengan sisa teks ditolak");
    check(!parseDoubleStrict("nan", d), "parsing: NaN ditolak");
    check(!parseDoubleStrict("inf", d), "parsing: infinity ditolak");

    int i = 0;
    check(parseIntStrict("42", i) && i == 42, "parsing: integer valid");
    check(!parseIntStrict("42x", i), "parsing: integer dengan sisa teks ditolak");
    check(!parseIntStrict("2147483648", i), "parsing: integer overflow int ditolak");

    bool ok = false;
    check(statusFromString("VALID", ok) == CandidateStatus::Valid && ok,
          "parsing: status VALID dikenali");
    statusFromString("valid", ok);
    check(!ok, "parsing: status huruf kecil ditolak");
    check(toLowerAscii("AbC") == "abc", "parsing: toLowerAscii");
    check(containsIgnoreCase("Kulkas Zona-14", "KULKAS"), "parsing: containsIgnoreCase substring");
    check(!containsIgnoreCase("Kulkas", "xyz"), "parsing: containsIgnoreCase tidak cocok");
}

void testCallTrace() {
    AppState state;
    addValid(state, "T1", "Trace", 100, 2, 1, 20, 10);
    addValid(state, "T2", "Trace", 200, 4, 2, 30, 20);
    ScoreResult result;
    CallTrace trace;
    const std::vector<RankedEntry> ranking = showRanking(state.list, state.params, result, &trace);
    check(ranking.size() == 2, "call stack: ranking dihasilkan");

    const int enterShow = indexOfEvent(trace.events, "ENTER showRanking");
    const int enterBuild = indexOfEvent(trace.events, "ENTER buildRanking");
    const int enterSort = indexOfEvent(trace.events, "ENTER selectionSortRanking");
    const int exitSort = indexOfEvent(trace.events, "EXIT  selectionSortRanking");
    const int exitBuild = indexOfEvent(trace.events, "EXIT  buildRanking");
    const int exitShow = indexOfEvent(trace.events, "EXIT  showRanking");
    check(enterShow >= 0 && enterBuild >= 0 && enterSort >= 0 && exitSort >= 0
              && exitBuild >= 0 && exitShow >= 0,
          "call stack: semua event ENTER/EXIT terekam");
    check(enterShow < enterBuild && enterBuild < enterSort && enterSort < exitSort
              && exitSort < exitBuild && exitBuild < exitShow,
          "call stack: nesting showRanking->buildRanking->selectionSort valid");
}

void testMenuSmoke() {
    {
        std::istringstream input("10\n\n5\n6\n2\n11\n");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: load+skor+ranking+tampil+keluar tanpa error");
        check(state.list.count() == 30, "menu: dataset termuat 30 record");
        check(containsText(output.str(), "30 record dimuat"), "menu: pesan load 30 record");
        check(containsText(output.str(), "Ringkasan: VALID=30"), "menu: ringkasan skor VALID=30");
        check(containsText(output.str(), "Rank | ID"), "menu: tabel ranking tampil");
    }

    {
        std::istringstream input("0\nabc\n12\n\n11\n");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: input tidak valid tetap dapat keluar normal");
        check(containsText(output.str(), "Pilihan di luar rentang"), "menu: tolak pilihan di luar rentang");
        check(containsText(output.str(), "Pilihan harus berupa angka"), "menu: tolak pilihan nonangka");
        check(containsText(output.str(), "Pilihan tidak boleh kosong"), "menu: tolak pilihan kosong");
    }

    {
        std::istringstream input("");
        std::ostringstream output;
        AppState state;
        const int rc = runMenu(input, output, state);
        check(rc == 0, "menu: EOF keluar aman");
        check(containsText(output.str(), "Input berakhir (EOF)"), "menu: pesan EOF jelas");
    }
}

} // namespace

int main() {
    testCrud();
    testValidationBoundaries();
    testM1M2Controlled();
    testConstantRuleAndEmptyRanking();
    testSortTieAndSearch();
    testListPointerOperations();
    testManualStackAndUndo();
    testSaveLoad();
    testDatasetIntegrity30();
    testCategoryAndParsing();
    testCallTrace();
    testMenuSmoke();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures
              << " -> " << (failures == 0 ? "PASS" : "FAIL") << '\n';
    return failures == 0 ? 0 : 1;
}
