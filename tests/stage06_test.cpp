#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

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
                    double daya, double durasi, double frek) {
    Candidate c;
    c.id = id;
    c.nama = name;
    c.dayaWatt = daya;
    c.durasiJamPerHari = durasi;
    c.frekuensiKaliPerHari = frek;
    c.targetPenghematanPersen = 20.0;
    c.realisasiPenghematanPersen = 10.0;
    c.hariPerPeriode = 30;
    c.tarifRpPerKwh = 1500.0;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    c.status = CandidateStatus::Valid;
    return c;
}

void testKonversiPerIndikator() {
    bool constant = false;

    // Daya (COST, min=100, max=500): min -> 100, max -> 0, tengah 300 -> 50
    check(near(scoreDayaWatt(100.0, 100.0, 500.0, constant), 100.0) && !constant, "daya COST: min mendapat 100");
    check(near(scoreDayaWatt(500.0, 100.0, 500.0, constant), 0.0) && !constant, "daya COST: max mendapat 0");
    check(near(scoreDayaWatt(300.0, 100.0, 500.0, constant), 50.0) && !constant, "daya COST: tengah 50");

    // Durasi (COST, min=1, max=9): tengah 5 -> 50
    check(near(scoreDurasiJamPerHari(1.0, 1.0, 9.0, constant), 100.0) && !constant, "durasi COST: min 100");
    check(near(scoreDurasiJamPerHari(9.0, 1.0, 9.0, constant), 0.0) && !constant, "durasi COST: max 0");
    check(near(scoreDurasiJamPerHari(5.0, 1.0, 9.0, constant), 50.0) && !constant, "durasi COST: tengah 50");

    // Frekuensi (COST, min=1, max=5): tengah 3 -> 50
    check(near(scoreFrekuensiKaliPerHari(1.0, 1.0, 5.0, constant), 100.0) && !constant, "frekuensi COST: min 100");
    check(near(scoreFrekuensiKaliPerHari(5.0, 1.0, 5.0, constant), 0.0) && !constant, "frekuensi COST: max 0");
    check(near(scoreFrekuensiKaliPerHari(3.0, 1.0, 5.0, constant), 50.0) && !constant, "frekuensi COST: tengah 50");

    // max==min => 50
    check(near(scoreDayaWatt(200.0, 200.0, 200.0, constant), 50.0) && constant, "daya max==min: 50 + flag");
    check(near(scoreDurasiJamPerHari(5.0, 5.0, 5.0, constant), 50.0) && constant, "durasi max==min: 50 + flag");
    check(near(scoreFrekuensiKaliPerHari(2.0, 2.0, 2.0, constant), 50.0) && constant, "frekuensi max==min: 50 + flag");

    // BENEFIT/URGENCY (aturan umum)
    check(near(scoreBenefit(10.0, 0.0, 20.0, constant), 50.0) && !constant, "benefit: tengah 50");
    check(near(scoreUrgency(20.0, 0.0, 20.0, constant), 100.0) && !constant, "urgency: max 100 (seperti benefit)");
}

void testAgregasiM1() {
    // contoh manual: skor daya=80, durasi=60, frekuensi=40
    // M1 = 0.35*80 + 0.40*60 + 0.25*40 = 28 + 24 + 10 = 62
    const double m1 = aggregateM1(80.0, 60.0, 40.0);
    check(near(m1, 62.0), "agregasi M1: contoh manual 62.0");

    // bobot total 100%: (0.35+0.40+0.25)*100 = 100
    check(near(aggregateM1(100.0, 100.0, 100.0), 100.0), "agregasi M1: bobot total 100%");

    // tanpa pembulatan intermediate (presisi internal)
    const double m1b = aggregateM1(33.3333333333, 66.6666666667, 50.0);
    const double expected = 0.35 * 33.3333333333 + 0.40 * 66.6666666667 + 0.25 * 50.0;
    check(near(m1b, expected), "agregasi M1: presisi internal terjaga");
}

void testCalculateM1DatasetKecil() {
    LinkedList list;
    // min daya 100, max 500; min durasi 2, max 10; min frek 1, max 5
    list.insertBack(makeValid("A", "Alat A", 100.0, 2.0, 1.0));  // semua min (terbaik) -> 100
    list.insertBack(makeValid("B", "Alat B", 500.0, 10.0, 5.0)); // semua max (terburuk) -> 0
    list.insertBack(makeValid("C", "Alat C", 300.0, 6.0, 3.0));  // tengah -> 50

    ScoreResult r = calculateM1(list);
    check(r.validCount == 3 && r.incompleteCount == 0 && r.invalidCount == 0, "M1 dataset kecil: 3 VALID");

    const Node* a = list.findById("A");
    const Node* b = list.findById("B");
    const Node* c = list.findById("C");
    check(a && near(a->data.skorDaya, 100.0) && near(a->data.skorDurasi, 100.0) && near(a->data.skorFrekuensi, 100.0),
          "M1 A (min): indikator 100");
    check(a && near(a->data.m1, 100.0), "M1 A: agregasi 100");
    check(b && near(b->data.skorDaya, 0.0) && near(b->data.skorDurasi, 0.0) && near(b->data.skorFrekuensi, 0.0),
          "M1 B (max): indikator 0");
    check(b && near(b->data.m1, 0.0), "M1 B: agregasi 0");
    check(c && near(c->data.skorDaya, 50.0) && near(c->data.skorDurasi, 50.0) && near(c->data.skorFrekuensi, 50.0),
          "M1 C (tengah): indikator 50");
    check(c && near(c->data.m1, 50.0), "M1 C: agregasi 50");

    std::cout << "INFO M1 manual: A.M1=" << std::fixed << std::setprecision(6) << a->data.m1
              << " B.M1=" << b->data.m1 << " C.M1=" << c->data.m1 << "\n";
}

void testMaxSama() {
    LinkedList list;
    list.insertBack(makeValid("A", "A", 200.0, 5.0, 2.0));
    list.insertBack(makeValid("B", "B", 200.0, 5.0, 2.0));
    ScoreResult r = calculateM1(list);
    const Node* a = list.findById("A");
    const Node* b = list.findById("B");
    check(a && near(a->data.skorDaya, 50.0) && near(a->data.skorDurasi, 50.0) && near(a->data.skorFrekuensi, 50.0),
          "max==min: semua indikator 50");
    check(a && b && near(a->data.m1, 50.0) && near(b->data.m1, 50.0), "max==min: M1=50 untuk semua");
    bool noted = false;
    for (std::size_t i = 0; i < r.notes.size(); ++i) {
        if (r.notes[i].find("max==min") != std::string::npos) noted = true;
    }
    check(noted, "max==min: ada catatan");
}

void testDataKosongInvalidIncomplete() {
    LinkedList list;
    // kosong
    ScoreResult r0 = calculateM1(list);
    check(r0.validCount == 0, "kosong: validCount 0");

    // DATA_INCOMPLETE (daya NaN)
    Candidate inc = makeValid("X", "Incomplete", 100.0, 2.0, 1.0);
    inc.dayaWatt = std::numeric_limits<double>::quiet_NaN();
    list.insertBack(inc);

    // INVALID (durasi di luar rentang)
    Candidate inv = makeValid("Y", "Invalid", 100.0, 25.0, 1.0);
    list.insertBack(inv);

    // VALID
    list.insertBack(makeValid("Z", "Valid", 100.0, 2.0, 1.0));

    ScoreResult r = calculateM1(list);
    check(r.validCount == 1 && r.incompleteCount == 1 && r.invalidCount == 1,
          "campuran: 1 valid, 1 incomplete, 1 invalid");
    const Node* x = list.findById("X");
    const Node* y = list.findById("Y");
    const Node* z = list.findById("Z");
    check(x && x->data.status == CandidateStatus::DataIncomplete, "campuran: X DATA_INCOMPLETE");
    check(y && y->data.status == CandidateStatus::Invalid, "campuran: Y INVALID");
    check(z && z->data.status == CandidateStatus::Valid && near(z->data.m1, 50.0),
          "campuran: Z VALID dihitung (sendirian => 50)");
    // incomplete/invalid tidak diberi skor 0 default; skor tetap NaN (tidak dihitung)
    check(x && std::isnan(x->data.m1), "campuran: X tidak diberi skor M1 (NaN)");
    check(y && std::isnan(y->data.m1), "campuran: Y tidak diberi skor M1 (NaN)");
}

void testBatasKategori() {
    // Rubrik kategori simulasi (asumsi, bukan kebijakan resmi)
    check(categoryForScore(80.0) == "Sangat Baik", "kategori: batas 80 => Sangat Baik");
    check(categoryForScore(79.99) == "Baik", "kategori: 79.99 => Baik");
    check(categoryForScore(65.0) == "Baik", "kategori: batas 65 => Baik");
    check(categoryForScore(64.99) == "Cukup", "kategori: 64.99 => Cukup");
    check(categoryForScore(50.0) == "Cukup", "kategori: batas 50 => Cukup");
    check(categoryForScore(49.99) == "Perlu Optimalisasi", "kategori: 49.99 => Perlu Optimalisasi");
}

void testDatasetAktual() {
    LinkedList list;
    CsvLoadResult load = loadCandidatesFromCsv("data/dataset_synthetic.csv", list);
    check(!load.fatal && load.loaded == 30, "dataset aktual: 30 termuat");

    ScoreResult r = calculateM1(list);
    check(r.validCount == 30 && r.incompleteCount == 0 && r.invalidCount == 0, "dataset aktual: 30 VALID");

    // ID 30: daya 5 (min dataset), durasi 1 (min dataset), frekuensi 2 (min dataset=1, max=6)
    // skor frekuensi COST = 100*(max-x)/(max-min) = 100*(6-2)/(6-1)=80
    const Node* n30 = list.findById("30");
    check(n30 && near(n30->data.skorDaya, 100.0), "dataset ID30: daya min => 100");
    check(n30 && near(n30->data.skorDurasi, 100.0), "dataset ID30: durasi min => 100");
    check(n30 && near(n30->data.skorFrekuensi, 80.0), "dataset ID30: frekuensi=2 (min1,max6) => 80");
    check(n30 && near(n30->data.m1, 0.35*100.0 + 0.40*100.0 + 0.25*80.0), "dataset ID30: M1 manual = 95.0");

    // ID 26: durasi 24 (max) => skor durasi 0
    const Node* n26 = list.findById("26");
    check(n26 && near(n26->data.skorDurasi, 0.0), "dataset ID26: durasi max (24) => 0");

    // ID 29: daya 5000 (max) => skor daya 0
    const Node* n29 = list.findById("29");
    check(n29 && near(n29->data.skorDaya, 0.0), "dataset ID29: daya max (5000) => 0");

    // semua M1 dalam rentang [0,100]
    bool inRange = true;
    for (const Node* cur = list.head(); cur != nullptr; cur = cur->next) {
        if (cur->data.status == CandidateStatus::Valid) {
            if (cur->data.m1 < -1e-9 || cur->data.m1 > 100.0 + 1e-9) inRange = false;
        }
    }
    check(inRange, "dataset aktual: semua M1 dalam [0,100]");

    std::cout << "INFO dataset M1: ID30=" << n30->data.m1 << " ID26(durasi24)=" << n26->data.m1
              << " ID29(daya5000)=" << n29->data.m1 << "\n";
}

} // namespace

int main() {
    std::cout << std::fixed << std::setprecision(6);
    testKonversiPerIndikator();
    testAgregasiM1();
    testCalculateM1DatasetKecil();
    testMaxSama();
    testDataKosongInvalidIncomplete();
    testBatasKategori();
    testDatasetAktual();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures << " -> "
              << (failures == 0 ? "PASS" : "FAIL") << "\n";
    return failures == 0 ? 0 : 1;
}
