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

void testManualStack() {
    ActionStack stack(3);
    check(stack.isEmpty(), "stack: kosong saat dibuat");
    check(stack.size() == 0, "stack: size 0 saat dibuat");
    check(stack.capacity() == 3, "stack: kapasitas tetap 3");
    check(stack.peek() == nullptr, "stack: peek kosong = nullptr");

    check(stack.push(makeAction(ActionType::Add, "1")), "stack: push 1");
    check(stack.push(makeAction(ActionType::Add, "2")), "stack: push 2");
    check(stack.push(makeAction(ActionType::Delete, "3")), "stack: push 3");
    check(stack.size() == 3, "stack: size 3 setelah tiga push");
    check(!stack.push(makeAction(ActionType::Add, "4")), "stack: push ke-4 ditolak (overflow)");
    check(stack.size() == 3, "stack: size tetap 3 saat overflow");
    check(stack.peek() != nullptr && stack.peek()->id == "3", "stack: peek = elemen teratas (3)");

    const std::vector<ActionRecord> snapshot = stack.snapshotTopDown();
    check(snapshot.size() == 3, "stack: snapshot berisi 3 elemen");
    check(snapshot.size() == 3 && snapshot[0].id == "3" && snapshot[1].id == "2"
              && snapshot[2].id == "1",
          "stack: snapshot urutan LIFO (3,2,1)");

    ActionRecord out;
    check(stack.pop(out) && out.id == "3", "stack: pop pertama = 3 (LIFO)");
    check(stack.pop(out) && out.id == "2", "stack: pop kedua = 2 (LIFO)");
    check(stack.pop(out) && out.id == "1", "stack: pop ketiga = 1 (LIFO)");
    check(!stack.pop(out), "stack: pop pada stack kosong ditolak");
    check(stack.isEmpty(), "stack: kosong setelah semua pop");

    stack.push(makeAction(ActionType::Update, "9"));
    stack.clear();
    check(stack.isEmpty() && stack.size() == 0, "stack: clear mengosongkan stack");
}

void testUndoAddLifo() {
    AppState state;
    std::string message;
    check(addCandidateFromInput(state, makeValid("A", "Alpha", 100, 2, 1, 20, 10), message),
          "undo: tambah A");
    check(addCandidateFromInput(state, makeValid("B", "Beta", 200, 3, 2, 30, 20), message),
          "undo: tambah B");
    check(state.undoStack.size() == 2, "undo: stack berisi 2 aksi");
    check(state.undoStack.peek() != nullptr && state.undoStack.peek()->id == "B",
          "undo: top stack adalah aksi terakhir (B)");

    check(undoLastAction(state, message), "undo: undo aksi terakhir");
    check(containsText(message, "undo ADD") && containsText(message, "B"),
          "undo: pesan undo ADD B");
    check(state.list.findById("B") == nullptr, "undo: B terhapus setelah undo");
    check(state.list.findById("A") != nullptr, "undo: A masih ada (LIFO)");

    check(undoLastAction(state, message), "undo: undo aksi kedua");
    check(state.list.empty(), "undo: list kosong setelah semua undo");
    check(!undoLastAction(state, message), "undo: stack kosong ditolak");
    check(containsText(message, "tidak ada aksi"), "undo: pesan stack kosong");
}

void testUndoUpdateDelete() {
    {
        AppState state;
        std::string message;
        addCandidateFromInput(state, makeValid("U1", "Nama Lama", 100, 2, 1, 20, 10), message);
        Candidate updated = makeValid("U1", "Nama Baru", 150, 4, 2, 25, 15);
        check(updateCandidateFromInput(state, "U1", updated, message), "undo: update U1");
        check(state.list.findById("U1")->data.nama == "Nama Baru", "undo: nama berubah");
        check(undoLastAction(state, message), "undo: undo update");
        check(containsText(message, "undo UPDATE"), "undo: pesan undo UPDATE");
        const Node* node = state.list.findById("U1");
        check(node != nullptr && node->data.nama == "Nama Lama", "undo: nama lama dipulihkan");
        check(node != nullptr && near(node->data.dayaWatt, 100.0), "undo: daya lama dipulihkan");
    }

    {
        AppState state;
        std::string message;
        addCandidateFromInput(state, makeValid("D1", "Akan Dihapus", 120, 3, 1, 20, 10), message);
        check(removeCandidateById(state, "D1", message), "undo: hapus D1");
        check(state.list.findById("D1") == nullptr, "undo: D1 hilang setelah hapus");
        check(undoLastAction(state, message), "undo: undo hapus");
        check(containsText(message, "undo DELETE"), "undo: pesan undo DELETE");
        const Node* node = state.list.findById("D1");
        check(node != nullptr && !node->data.nama.empty(), "undo: D1 dipulihkan");
        check(node != nullptr && node->data.nama == "Akan Dihapus", "undo: data D1 utuh");
        check(node != nullptr && node->data.status == CandidateStatus::Valid,
              "undo: status D1 tetap VALID");
    }
}

void testCsvEscapingRoundTrip() {
    AppState source;
    std::string message;
    const Candidate tricky = makeValid("Q1", "Peralatan \"Hemat\", Zona-1", 123.5, 2.25, 1.0, 20.0, 10.0);
    check(addCandidateFromInput(source, tricky, message), "csv: tambah record nama berkuot/koma");

    const std::string path = "/tmp/opencode/k02_stage09_escape.csv";
    check(saveCandidatesCsv(source.list, path, message), "csv: simpan record nama berkuot/koma");

    AppState loaded;
    check(loadCandidatesCsvTransactional(path, loaded, message),
          "csv: muat kembali record nama berkuot/koma");
    const Node* node = loaded.list.findById("Q1");
    check(node != nullptr && node->data.nama == tricky.nama,
          "csv: escaping nama dengan koma dan kuot round-trip");
    check(node != nullptr && near(node->data.dayaWatt, 123.5),
          "csv: nilai daya round-trip pada nama berkuot");
}

void testFullDatasetRoundTrip() {
    AppState original;
    std::string message;
    check(loadCandidatesCsvTransactional("data/dataset_synthetic.csv", original, message),
          "round-trip: muat dataset 30 record");

    const std::string path = "/tmp/opencode/k02_stage09_dataset.csv";
    check(saveCandidatesCsv(original.list, path, message), "round-trip: simpan dataset");
    AppState reloaded;
    check(loadCandidatesCsvTransactional(path, reloaded, message), "round-trip: muat ulang dataset");
    check(reloaded.list.count() == 30, "round-trip: jumlah record tetap 30");

    bool same = true;
    const Node* a = original.list.head();
    const Node* b = reloaded.list.head();
    int compared = 0;
    while (a != nullptr && b != nullptr) {
        const Candidate& x = a->data;
        const Candidate& y = b->data;
        if (x.id != y.id || x.nama != y.nama || x.dayaWatt != y.dayaWatt
            || x.durasiJamPerHari != y.durasiJamPerHari
            || x.frekuensiKaliPerHari != y.frekuensiKaliPerHari
            || x.targetPenghematanPersen != y.targetPenghematanPersen
            || x.realisasiPenghematanPersen != y.realisasiPenghematanPersen
            || x.hariPerPeriode != y.hariPerPeriode
            || x.tarifRpPerKwh != y.tarifRpPerKwh
            || x.status != y.status || x.dataOrigin != y.dataOrigin || x.seed != y.seed) {
            same = false;
        }
        ++compared;
        a = a->next;
        b = b->next;
    }
    check(a == nullptr && b == nullptr && compared == 30, "round-trip: 30 pasangan record dibandingkan");
    check(same, "round-trip: seluruh field identik setelah save/load");
}

void testTransactionalLoadRejectsBadFiles() {
    const std::string dir = "/tmp/opencode/";

    struct Case {
        std::string path;
        std::string content;
        std::string label;
    };
    const std::vector<Case> cases = {
        {dir + "k02_empty.csv", "", "file kosong"},
        {dir + "k02_bad_header.csv", "id,nama_peralatan\n1,Contoh\n", "header rusak"},
        {dir + "k02_missing_fields.csv", std::string(kHeader) + "\n1,Hanya Nama\n", "field kurang"},
        {dir + "k02_duplicate.csv",
         std::string(kHeader)
             + "\n1,A,100,2,1,20,10,30,1500,VALID,SYNTHETIC,42"
               "\n1,B,200,3,1,20,10,30,1500,VALID,SYNTHETIC,42\n",
         "ID duplikat"},
        {dir + "k02_bad_quote.csv",
         std::string(kHeader) + "\n1,\"Belum ditutup,100,2,1,20,10,30,1500,VALID,SYNTHETIC,42\n",
         "kuot tidak tertutup"},
    };

    for (std::size_t i = 0; i < cases.size(); ++i) {
        writeFile(cases[i].path, cases[i].content);
        AppState guard;
        std::string message;
        addCandidateFromInput(guard, makeValid("777", "Penjaga", 100, 2, 1, 20, 10), message);
        const bool loaded = loadCandidatesCsvTransactional(cases[i].path, guard, message);
        check(!loaded, "transactional: tolak " + cases[i].label);
        check(guard.list.count() == 1 && guard.list.findById("777") != nullptr,
              "transactional: data aktif utuh setelah tolak " + cases[i].label);
    }

    {
        AppState guard;
        std::string message;
        addCandidateFromInput(guard, makeValid("777", "Penjaga", 100, 2, 1, 20, 10), message);
        check(!loadCandidatesCsvTransactional("/tmp/opencode/k02_tidak_ada.csv", guard, message),
              "transactional: tolak file tidak ditemukan");
        check(guard.list.count() == 1, "transactional: data aktif utuh saat file tidak ada");
    }

    {
        AppState guard;
        std::string message;
        addCandidateFromInput(guard, makeValid("777", "Penjaga", 100, 2, 1, 20, 10), message);
        check(!loadCandidatesCsvTransactional("tests/fixtures/csv_with_bad_rows.csv", guard, message),
              "transactional: tolak fixture dengan baris rusak");
        check(guard.list.count() == 1 && guard.list.findById("777") != nullptr,
              "transactional: data aktif utuh setelah fixture rusak");
    }
}

void testWriteErrors() {
    AppState state;
    std::string message;
    addCandidateFromInput(state, makeValid("W1", "Tulis", 100, 2, 1, 20, 10), message);
    check(!saveCandidatesCsv(state.list, "/tmp/opencode/tidak_ada_dir_k02/file.csv", message),
          "file: error tulis saat direktori tidak ada");
    check(containsText(message, "tidak dapat membuka file"), "file: pesan error tulis jelas");
}

void testMenuUndoIntegration() {
    std::istringstream input(
        "1\n301\nA\n100\n2\n1\n20\n10\n30\n1500\n42\n"
        "1\n302\nB\n200\n4\n2\n30\n25\n30\n1500\n42\n"
        "8\ny\n8\ny\n11\n");
    std::ostringstream output;
    AppState state;
    const int rc = runMenu(input, output, state);
    check(rc == 0, "menu undo: keluar normal");
    check(state.list.empty(), "menu undo: dua aksi ADD berhasil di-undo (LIFO)");
    check(state.undoStack.isEmpty(), "menu undo: stack kosong setelah dua undo");
    check(containsText(output.str(), "Stack LIFO"), "menu undo: riwayat menampilkan Stack LIFO");
    check(containsText(output.str(), "undo ADD: record 302 dihapus"),
          "menu undo: undo pertama menghapus record terakhir (302)");
    check(containsText(output.str(), "undo ADD: record 301 dihapus"),
          "menu undo: undo kedua menghapus record sebelumnya (301)");
}

void testMenuUndoEmptyNoPrompt() {
    std::istringstream input("8\n11\n");
    std::ostringstream output;
    AppState state;
    const int rc = runMenu(input, output, state);
    check(rc == 0, "menu undo: riwayat kosong tidak menggantung");
    check(containsText(output.str(), "Belum ada aksi"), "menu undo: pesan riwayat kosong");
}

} // namespace

int main() {
    testManualStack();
    testUndoAddLifo();
    testUndoUpdateDelete();
    testCsvEscapingRoundTrip();
    testFullDatasetRoundTrip();
    testTransactionalLoadRejectsBadFiles();
    testWriteErrors();
    testMenuUndoIntegration();
    testMenuUndoEmptyNoPrompt();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures
              << " -> " << (failures == 0 ? "PASS" : "FAIL") << '\n';
    return failures == 0 ? 0 : 1;
}
