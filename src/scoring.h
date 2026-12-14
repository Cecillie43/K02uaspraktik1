#pragma once

#include "linked_list.h"

#include <string>
#include <vector>

namespace k02 {

struct ScoreParams {
    int hariPerPeriode = 30;
    double tarifRpPerKwh = 1500.0;
};

struct ScoreResult {
    int validCount = 0;
    int incompleteCount = 0;
    int invalidCount = 0;
    std::vector<std::string> notes;
};

// Konversi skor generik
double scoreBenefit(double x, double minValue, double maxValue, bool& usedConstantRule);
double scoreCost(double x, double minValue, double maxValue, bool& usedConstantRule);
double scoreUrgency(double x, double minValue, double maxValue, bool& usedConstantRule);

// M1 - fungsi konversi per indikator (K02, semua COST)
// Daya peralatan (Watt), bobot 35%
double scoreDayaWatt(double value, double minValue, double maxValue, bool& usedConstantRule);
// Durasi penggunaan (jam/hari), bobot 40%
double scoreDurasiJamPerHari(double value, double minValue, double maxValue, bool& usedConstantRule);
// Frekuensi penggunaan (kali/hari), bobot 25%
double scoreFrekuensiKaliPerHari(double value, double minValue, double maxValue, bool& usedConstantRule);

// Agregasi M1 = 0.35*daya + 0.40*durasi + 0.25*frekuensi (bobot total 100%)
double aggregateM1(double skorDaya, double skorDurasi, double skorFrekuensi);

// M2 - turunan indikator (K02)
double computeBaselineKwh(double dayaWatt, double durasiJamPerHari, int hariPerPeriode);
double computeEnergiSetelahKwh(double baselineKwh, double realisasiPenghematanPersen);
double computePotensiPenghematanKwh(double baselineKwh, double realisasiPenghematanPersen); // BENEFIT, clamp >=0
double computeKesenjanganTargetPersen(double targetPenghematanPersen, double realisasiPenghematanPersen); // COST, abs % poin
double computeBiayaEnergiRp(double energiSetelahKwh, double tarifRpPerKwh); // COST

// M2 - fungsi konversi per indikator
// Potensi penghematan energi (kWh/bulan), bobot 40%, BENEFIT
double scorePotensiPenghematanKwh(double value, double minValue, double maxValue, bool& usedConstantRule);
// Kesenjangan terhadap target penghematan (% poin), bobot 35%, COST
double scoreKesenjanganTargetPersen(double value, double minValue, double maxValue, bool& usedConstantRule);
// Biaya energi (Rp/bulan), bobot 25%, COST
double scoreBiayaEnergiRp(double value, double minValue, double maxValue, bool& usedConstantRule);

// Agregasi M2 = 0.40*potensi + 0.35*gap + 0.25*biaya (bobot total 100%)
double aggregateM2(double skorPotensi, double skorGap, double skorBiaya);

// Hitung hanya M2 untuk record VALID. Record DATA_INCOMPLETE/INVALID dilewati.
ScoreResult calculateM2(LinkedList& list, const ScoreParams& params);

// Hitung hanya M1 untuk record VALID. Record DATA_INCOMPLETE/INVALID dilewati.
ScoreResult calculateM1(LinkedList& list);

// Menghitung turunan dan skor M1/M2/S untuk record VALID pada linked list.
// Record DATA_INCOMPLETE/INVALID dilewati (tidak diranking).
ScoreResult calculateScores(LinkedList& list, const ScoreParams& params);

std::string categoryForScore(double s);

} // namespace k02
