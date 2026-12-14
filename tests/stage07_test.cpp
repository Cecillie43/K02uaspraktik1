#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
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

void testTurunan() {
    // baseline = daya/1000 * durasi * hari
    check(near(computeBaselineKwh(1000.0, 5.0, 30), 150.0), "turunan: baseline 1000W*5h*30 = 150 kWh");
    check(near(computeBaselineKwh(500.0, 2.0, 30), 30.0), "turunan: baseline 500W*2h*30 = 30 kWh");
    check(near(computeBaselineKwh(0.0, 10.0, 30), 0.0), "turunan: daya 0 => baseline 0 (aman)");

    // setelah = baseline * (1 - realisasi/100)
    check(near(computeEnergiSetelahKwh(150.0, 20.0), 120.0), "turunan: setelah 20% dari 150 = 120");
    check(near(computeEnergiSetelahKwh(150.0, 0.0), 150.0), "turunan: realisasi 0% => setelah=baseline");
    check(near(computeEnergiSetelahKwh(150.0, 100.0), 0.0), "turunan: realisasi 100% => setelah=0");

    // potensi = max(0, baseline - setelah) = max(0, baseline * realisasi/100)
    check(near(computePotensiPenghematanKwh(150.0, 20.0), 30.0), "turunan: potensi 30 kWh");
    check(near(computePotensiPenghematanKwh(150.0, 0.0), 0.0), "turunan: potensi 0 saat realisasi 0");
    // kasus defensif: realisasi negatif (di luar domain) -> clamp ke 0, tidak negatif
    check(near(computePotensiPenghematanKwh(100.0, -10.0), 0.0), "turunan: potensi clamp ke 0 (realisasi negatif defensif)");

    // gap = abs(target - realisasi)
    check(near(computeKesenjanganTargetPersen(20.0, 15.0), 5.0), "turunan: gap 5 pp");
    check(near(computeKesenjanganTargetPersen(15.0, 20.0), 5.0), "turunan: gap absolut");
    check(near(computeKesenjanganTargetPersen(20.0, 20.0), 0.0), "turunan: gap 0 saat tepat target");

    // biaya = setelah * tarif
    check(near(computeBiayaEnergiRp(120.0, 1500.0), 180000.0), "turunan: biaya 120*1500=180000");
    check(near(computeBiayaEnergiRp(0.0, 1500.0), 0.0), "turunan: biaya 0 saat energi 0");
}

void testKonversiM2() {
    bool constant = false;

    // Potensi BENEFIT (min=0,max=100)
    check(near(scorePotensiPenghematanKwh(0.0, 0.0, 100.0, constant), 0.0) && !constant, "potensi BENEFIT: min 0");
    check(near(scorePotensiPenghematanKwh(100.0, 0.0, 100.0, constant), 100.0) && !constant, "potensi BENEFIT: max 100");
    check(near(scorePotensiPenghematanKwh(50.0, 0.0, 100.0, constant), 50.0) && !constant, "potensi BENEFIT: tengah 50");

    // Gap COST (min=0,max=20)
    check(near(scoreKesenjanganTargetPersen(0.0, 0.0, 20.0, constant), 100.0) && !constant, "gap COST: 0 pp => 100");
    check(near(scoreKesenjanganTargetPersen(20.0, 0.0, 20.0, constant), 0.0) && !constant, "gap COST: 20 pp => 0");
    check(near(scoreKesenjanganTargetPersen(10.0, 0.0, 20.0, constant), 50.0) && !constant, "gap COST: tengah 50");

    // Biaya COST (min=100000,max=500000)
    check(near(scoreBiayaEnergiRp(100000.0, 100000.0, 500000.0, constant), 100.0) && !constant, "biaya COST: min 100");
    check(near(scoreBiayaEnergiRp(500000.0, 100000.0, 500000.0, constant), 0.0) && !constant, "biaya COST: max 0");
    check(near(scoreBiayaEnergiRp(300000.0, 100000.0, 500000.0, constant), 50.0) && !constant, "biaya COST: tengah 50");

    // max==min
    check(near(scorePotensiPenghematanKwh(10.0, 10.0, 10.0, constant), 50.0) && constant, "potensi max==min: 50");
    check(near(scoreKesenjanganTargetPersen(5.0, 5.0, 5.0, constant), 50.0) && constant, "gap max==min: 50");
    check(near(scoreBiayaEnergiRp(1000.0, 1000.0, 1000.0, constant), 50.0) && constant, "biaya max==min: 50");
}

void testAgregasiM2() {
    // M2 = 0.40*potensi + 0.35*gap + 0.25*biaya
    const double m2 = aggregateM2(80.0, 60.0, 40.0);
    check(near(m2, 0.40*80.0 + 0.35*60.0 + 0.25*40.0), "agregasi M2: contoh manual 63.0");
    check(near(m2, 63.0), "agregasi M2: nilai 63.0");
    check(near(aggregateM2(100.0, 100.0, 100.0), 100.0), "agregasi M2: bobot total 100%");
    check(near(aggregateM2(0.0, 0.0, 0.0), 0.0), "agregasi M2: nol");
}

void testCalculateM2DatasetKecil() {
    LinkedList list;
    // Dua record dengan nilai terkontrol (hari=30, tarif=1500)
    // A: 1000W,10h, target20,realisasi20 -> baseline 300 kWh, setelah 240, potensi 60, gap 0, biaya 360000
    // B: 2000W,10h, target20,realisasi10 -> baseline 600 kWh, setelah 540, potensi 60? wait: 600*(0.1)=60
    // better use distinct values
    list.insertBack(makeValid("A", "A", 1000.0, 10.0, 1.0, 20.0, 20.0));
    // baseline=300, setelah=240, potensi=60, gap=0, biaya=360000
    list.insertBack(makeValid("B", "B", 2000.0, 10.0, 1.0, 30.0, 10.0));
    // baseline=600, setelah=540, potensi=60? 600*0.1=60 yes; gap=20, biaya=810000
    // need potensi different; change B realisasi to 5%
    // Easier: construct manually
    LinkedList list2;
    list2.insertBack(makeValid("A", "A", 1000.0, 10.0, 1.0, 20.0, 20.0));
    // baseline 300, setelah 240, potensi 60, gap 0, biaya 360000
    list2.insertBack(makeValid("B", "B", 1000.0, 10.0, 1.0, 20.0, 0.0));
    // baseline 300, setelah 300, potensi 0, gap 20, biaya 450000
    list2.insertBack(makeValid("C", "C", 1000.0, 10.0, 1.0, 20.0, 10.0));
    // baseline 300, setelah 270, potensi 30, gap 10, biaya 405000

    ScoreParams p; p.hariPerPeriode = 30; p.tarifRpPerKwh = 1500.0;
    ScoreResult r = calculateM2(list2, p);
    check(r.validCount == 3, "M2 dataset kecil: 3 VALID");

    const Node* a = list2.findById("A");
    const Node* b = list2.findById("B");
    const Node* c = list2.findById("C");
    check(a && near(a->data.potensiPenghematanKwh, 60.0), "M2 A: potensi 60");
    check(a && near(a->data.kesenjanganTargetPersen, 0.0), "M2 A: gap 0");
    check(a && near(a->data.biayaEnergiRp, 360000.0), "M2 A: biaya 360000");
    check(b && near(b->data.potensiPenghematanKwh, 0.0), "M2 B: potensi 0");
    check(b && near(b->data.kesenjanganTargetPersen, 20.0), "M2 B: gap 20");
    check(b && near(b->data.biayaEnergiRp, 450000.0), "M2 B: biaya 450000");

    // min/max: potensi 0..60, gap 0..20, biaya 360000..450000
    // A: potensi max => 100, gap min => 100, biaya min => 100 => M2 100
    check(a && near(a->data.skorPotensi, 100.0), "M2 A: skor potensi 100 (max)");
    check(a && near(a->data.skorGap, 100.0), "M2 A: skor gap 100 (min gap)");
    check(a && near(a->data.skorBiaya, 100.0), "M2 A: skor biaya 100 (min biaya)");
    check(a && near(a->data.m2, 100.0), "M2 A: agregasi 100");

    // B: potensi min => 0, gap max => 0, biaya max => 0 => M2 0
    check(b && near(b->data.skorPotensi, 0.0), "M2 B: skor potensi 0");
    check(b && near(b->data.skorGap, 0.0), "M2 B: skor gap 0");
    check(b && near(b->data.skorBiaya, 0.0), "M2 B: skor biaya 0");
    check(b && near(b->data.m2, 0.0), "M2 B: agregasi 0");

    // C: tengah
    check(c && near(c->data.skorPotensi, 50.0), "M2 C: skor potensi 50");
    check(c && near(c->data.skorGap, 50.0), "M2 C: skor gap 50");
    check(c && near(c->data.skorBiaya, 50.0), "M2 C: skor biaya 50");
    check(c && near(c->data.m2, 50.0), "M2 C: agregasi 50");

    std::cout << "INFO M2 manual: A=" << a->data.m2 << " B=" << b->data.m2 << " C=" << c->data.m2 << "\n";
}

void testMaxSamaDanKosong() {
    LinkedList list;
    list.insertBack(makeValid("A", "A", 100.0, 2.0, 1.0, 10.0, 10.0));
    list.insertBack(makeValid("B", "B", 100.0, 2.0, 1.0, 10.0, 10.0));
    ScoreParams p; p.hariPerPeriode = 30; p.tarifRpPerKwh = 1500.0;
    ScoreResult r = calculateM2(list, p);
    const Node* a = list.findById("A");
    check(a && near(a->data.skorPotensi, 50.0) && near(a->data.skorGap, 50.0) && near(a->data.skorBiaya, 50.0),
          "M2 max==min: indikator 50");
    check(a && near(a->data.m2, 50.0), "M2 max==min: M2=50");
    bool noted = false;
    for (std::size_t i = 0; i < r.notes.size(); ++i) if (r.notes[i].find("max==min") != std::string::npos) noted = true;
    check(noted, "M2 max==min: catatan ada");

    LinkedList empty;
    ScoreResult r0 = calculateM2(empty, p);
    check(r0.validCount == 0, "M2 kosong: validCount 0");
}

void testInvalidIncompleteTidakDihitung() {
    LinkedList list;
    Candidate inc = makeValid("X", "Inc", 100.0, 2.0, 1.0, 10.0, 5.0);
    inc.targetPenghematanPersen = std::numeric_limits<double>::quiet_NaN(); // DATA_INCOMPLETE
    list.insertBack(inc);

    Candidate inv = makeValid("Y", "Inv", 100.0, 2.0, 1.0, 10.0, 5.0);
    inv.realisasiPenghematanPersen = 200.0; // INVALID
    list.insertBack(inv);

    list.insertBack(makeValid("Z", "Val", 100.0, 2.0, 1.0, 10.0, 5.0));

    ScoreParams p; p.hariPerPeriode = 30; p.tarifRpPerKwh = 1500.0;
    ScoreResult r = calculateM2(list, p);
    check(r.validCount == 1 && r.incompleteCount == 1 && r.invalidCount == 1, "M2 campuran: 1/1/1");
    const Node* x = list.findById("X");
    const Node* y = list.findById("Y");
    check(x && std::isnan(x->data.m2), "M2 incomplete: m2 NaN (tidak diskor 0)");
    check(y && std::isnan(y->data.m2), "M2 invalid: m2 NaN (tidak diskor 0)");
}

void testDatasetAktual() {
    LinkedList list;
    CsvLoadResult load = loadCandidatesFromCsv("data/dataset_synthetic.csv", list);
    check(!load.fatal && load.loaded == 30, "dataset aktual: 30 termuat");
    ScoreParams p; p.hariPerPeriode = 30; p.tarifRpPerKwh = 1500.0;
    ScoreResult r = calculateM2(list, p);
    check(r.validCount == 30 && r.incompleteCount == 0 && r.invalidCount == 0, "dataset aktual M2: 30 VALID");

    // ID 27: realisasi 0% -> potensi 0
    const Node* n27 = list.findById("27");
    check(n27 && near(n27->data.potensiPenghematanKwh, 0.0), "dataset ID27: realisasi 0% => potensi 0");
    check(n27 && near(n27->data.skorPotensi, 0.0), "dataset ID27: skor potensi 0 (min)");

    // ID 28: realisasi 95% -> potensi besar, cek rumus manual dari nilai CSV aktual
    const Node* n28 = list.findById("28");
    // ID28 aktual: 70.3W, 13.08h, target 17.4%, realisasi 95%, hari 30, tarif 1500
    // baseline = 70.3/1000 * 13.08 * 30 = 27.58572 kWh
    // potensi = baseline * 0.95 = 26.206434
    // gap = |17.4 - 95.0| = 77.6
    // biaya = baseline * 0.05 * 1500 = 2068.929
    if (n28) {
        const double baseline = (70.3/1000.0)*13.08*30.0;
        const double potensi = baseline * 0.95;
        const double gap = std::fabs(17.4 - 95.0);
        const double biaya = baseline * 0.05 * 1500.0;
        check(near(n28->data.potensiPenghematanKwh, potensi, 1e-6), "dataset ID28: potensi manual");
        check(near(n28->data.kesenjanganTargetPersen, gap, 1e-6), "dataset ID28: gap manual");
        check(near(n28->data.biayaEnergiRp, biaya, 1e-4), "dataset ID28: biaya manual");
        std::cout << "INFO ID28 baseline=" << baseline << " potensi=" << n28->data.potensiPenghematanKwh
                  << " gap=" << n28->data.kesenjanganTargetPersen << " biaya=" << n28->data.biayaEnergiRp << "\n";
    } else {
        check(false, "dataset ID28 ditemukan");
    }

    // semua M2 dalam [0,100]
    bool inRange = true;
    for (const Node* cur = list.head(); cur != nullptr; cur = cur->next) {
        if (cur->data.status == CandidateStatus::Valid) {
            if (cur->data.m2 < -1e-9 || cur->data.m2 > 100.0 + 1e-9) inRange = false;
        }
    }
    check(inRange, "dataset aktual: semua M2 dalam [0,100]");

    // edge: ID 29 high load punya biaya besar (skor biaya rendah)
    const Node* n29 = list.findById("29");
    check(n29 && n29->data.biayaEnergiRp > 1000000.0, "dataset ID29: biaya besar (high load)");
    std::cout << "INFO ID27 potensi=" << n27->data.potensiPenghematanKwh << " ID29 biaya=" << n29->data.biayaEnergiRp << "\n";
}

} // namespace

int main() {
    std::cout << std::fixed << std::setprecision(6);
    testTurunan();
    testKonversiM2();
    testAgregasiM2();
    testCalculateM2DatasetKecil();
    testMaxSamaDanKosong();
    testInvalidIncompleteTidakDihitung();
    testDatasetAktual();

    std::cout << "SUMMARY checks=" << checks << " failures=" << failures << " -> "
              << (failures == 0 ? "PASS" : "FAIL") << "\n";
    return failures == 0 ? 0 : 1;
}
