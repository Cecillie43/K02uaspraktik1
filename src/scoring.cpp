#include "scoring.h"

#include <cmath>
#include <limits>

namespace k02 {

namespace {

struct MinMax {
    double minValue = std::numeric_limits<double>::infinity();
    double maxValue = -std::numeric_limits<double>::infinity();
    bool initialized = false;
};

void includeValue(MinMax& mm, double value) {
    if (!mm.initialized || value < mm.minValue) {
        mm.minValue = value;
    }
    if (!mm.initialized || value > mm.maxValue) {
        mm.maxValue = value;
    }
    mm.initialized = true;
}

} // namespace

double scoreBenefit(double x, double minValue, double maxValue, bool& usedConstantRule) {
    usedConstantRule = false;
    if (maxValue == minValue) {
        usedConstantRule = true;
        return 50.0;
    }
    return 100.0 * (x - minValue) / (maxValue - minValue);
}

double scoreCost(double x, double minValue, double maxValue, bool& usedConstantRule) {
    usedConstantRule = false;
    if (maxValue == minValue) {
        usedConstantRule = true;
        return 50.0;
    }
    return 100.0 * (maxValue - x) / (maxValue - minValue);
}

double scoreUrgency(double x, double minValue, double maxValue, bool& usedConstantRule) {
    // URGENCY diperlakukan seperti BENEFIT (nilai lebih besar = prioritas lebih tinggi).
    return scoreBenefit(x, minValue, maxValue, usedConstantRule);
}

double scoreDayaWatt(double value, double minValue, double maxValue, bool& usedConstantRule) {
    return scoreCost(value, minValue, maxValue, usedConstantRule);
}

double scoreDurasiJamPerHari(double value, double minValue, double maxValue, bool& usedConstantRule) {
    return scoreCost(value, minValue, maxValue, usedConstantRule);
}

double scoreFrekuensiKaliPerHari(double value, double minValue, double maxValue, bool& usedConstantRule) {
    return scoreCost(value, minValue, maxValue, usedConstantRule);
}

double aggregateM1(double skorDaya, double skorDurasi, double skorFrekuensi) {
    // Bobot M1: daya 35% + durasi 40% + frekuensi 25% = 100%
    return (0.35 * skorDaya) + (0.40 * skorDurasi) + (0.25 * skorFrekuensi);
}

double computeBaselineKwh(double dayaWatt, double durasiJamPerHari, int hariPerPeriode) {
    return (dayaWatt / 1000.0) * durasiJamPerHari * static_cast<double>(hariPerPeriode);
}

double computeEnergiSetelahKwh(double baselineKwh, double realisasiPenghematanPersen) {
    return baselineKwh * (1.0 - (realisasiPenghematanPersen / 100.0));
}

double computePotensiPenghematanKwh(double baselineKwh, double realisasiPenghematanPersen) {
    const double setelah = computeEnergiSetelahKwh(baselineKwh, realisasiPenghematanPersen);
    const double potensi = baselineKwh - setelah;
    return (potensi < 0.0) ? 0.0 : potensi;
}

double computeKesenjanganTargetPersen(double targetPenghematanPersen, double realisasiPenghematanPersen) {
    return std::fabs(targetPenghematanPersen - realisasiPenghematanPersen);
}

double computeBiayaEnergiRp(double energiSetelahKwh, double tarifRpPerKwh) {
    return energiSetelahKwh * tarifRpPerKwh;
}

double scorePotensiPenghematanKwh(double value, double minValue, double maxValue, bool& usedConstantRule) {
    return scoreBenefit(value, minValue, maxValue, usedConstantRule);
}

double scoreKesenjanganTargetPersen(double value, double minValue, double maxValue, bool& usedConstantRule) {
    return scoreCost(value, minValue, maxValue, usedConstantRule);
}

double scoreBiayaEnergiRp(double value, double minValue, double maxValue, bool& usedConstantRule) {
    return scoreCost(value, minValue, maxValue, usedConstantRule);
}

double aggregateM2(double skorPotensi, double skorGap, double skorBiaya) {
    // Bobot M2: potensi 40% + kesenjangan target 35% + biaya 25% = 100%
    return (0.40 * skorPotensi) + (0.35 * skorGap) + (0.25 * skorBiaya);
}

std::string categoryForScore(double s) {
    if (s >= 80.0) {
        return "Sangat Baik";
    }
    if (s >= 65.0) {
        return "Baik";
    }
    if (s >= 50.0) {
        return "Cukup";
    }
    return "Perlu Optimalisasi";
}

ScoreResult calculateM1(LinkedList& list) {
    ScoreResult result;

    MinMax daya;
    MinMax durasi;
    MinMax frekuensi;

    Node* current = list.head();
    while (current != nullptr) {
        Candidate& c = current->data;
        std::string reason;
        c.status = validateCandidate(c, reason);
        c.alasan = reason;

        if (c.status == CandidateStatus::Valid) {
            ++result.validCount;
            includeValue(daya, c.dayaWatt);
            includeValue(durasi, c.durasiJamPerHari);
            includeValue(frekuensi, c.frekuensiKaliPerHari);
        } else if (c.status == CandidateStatus::DataIncomplete) {
            ++result.incompleteCount;
        } else {
            ++result.invalidCount;
        }
        current = current->next;
    }

    if (result.validCount == 0) {
        result.notes.push_back("Tidak ada record VALID; normalisasi M1 tidak dilakukan.");
        return result;
    }

    current = list.head();
    while (current != nullptr) {
        Candidate& c = current->data;
        if (c.status == CandidateStatus::Valid) {
            bool constant = false;
            c.skorDaya = scoreDayaWatt(c.dayaWatt, daya.minValue, daya.maxValue, constant);
            c.skorDurasi = scoreDurasiJamPerHari(c.durasiJamPerHari, durasi.minValue, durasi.maxValue, constant);
            c.skorFrekuensi = scoreFrekuensiKaliPerHari(c.frekuensiKaliPerHari, frekuensi.minValue, frekuensi.maxValue, constant);
            c.m1 = aggregateM1(c.skorDaya, c.skorDurasi, c.skorFrekuensi);
        }
        current = current->next;
    }

    bool constant = false;
    scoreDayaWatt(0.0, daya.minValue, daya.maxValue, constant);
    if (constant) result.notes.push_back("Indikator daya_watt max==min: skor 50.");
    scoreDurasiJamPerHari(0.0, durasi.minValue, durasi.maxValue, constant);
    if (constant) result.notes.push_back("Indikator durasi_jam_per_hari max==min: skor 50.");
    scoreFrekuensiKaliPerHari(0.0, frekuensi.minValue, frekuensi.maxValue, constant);
    if (constant) result.notes.push_back("Indikator frekuensi_kali_per_hari max==min: skor 50.");

    return result;
}

ScoreResult calculateM2(LinkedList& list, const ScoreParams& params) {
    ScoreResult result;

    MinMax potensi;
    MinMax gap;
    MinMax biaya;

    Node* current = list.head();
    while (current != nullptr) {
        Candidate& c = current->data;
        std::string reason;
        c.status = validateCandidate(c, reason);
        c.alasan = reason;

        if (c.status == CandidateStatus::Valid) {
            ++result.validCount;

            const double baseline = computeBaselineKwh(c.dayaWatt, c.durasiJamPerHari, params.hariPerPeriode);
            const double setelah = computeEnergiSetelahKwh(baseline, c.realisasiPenghematanPersen);
            c.potensiPenghematanKwh = computePotensiPenghematanKwh(baseline, c.realisasiPenghematanPersen);
            c.kesenjanganTargetPersen = computeKesenjanganTargetPersen(c.targetPenghematanPersen, c.realisasiPenghematanPersen);
            c.biayaEnergiRp = computeBiayaEnergiRp(setelah, params.tarifRpPerKwh);

            includeValue(potensi, c.potensiPenghematanKwh);
            includeValue(gap, c.kesenjanganTargetPersen);
            includeValue(biaya, c.biayaEnergiRp);
        } else if (c.status == CandidateStatus::DataIncomplete) {
            ++result.incompleteCount;
        } else {
            ++result.invalidCount;
        }
        current = current->next;
    }

    if (result.validCount == 0) {
        result.notes.push_back("Tidak ada record VALID; normalisasi M2 tidak dilakukan.");
        return result;
    }

    current = list.head();
    while (current != nullptr) {
        Candidate& c = current->data;
        if (c.status == CandidateStatus::Valid) {
            bool constant = false;
            c.skorPotensi = scorePotensiPenghematanKwh(c.potensiPenghematanKwh, potensi.minValue, potensi.maxValue, constant);
            c.skorGap = scoreKesenjanganTargetPersen(c.kesenjanganTargetPersen, gap.minValue, gap.maxValue, constant);
            c.skorBiaya = scoreBiayaEnergiRp(c.biayaEnergiRp, biaya.minValue, biaya.maxValue, constant);
            c.m2 = aggregateM2(c.skorPotensi, c.skorGap, c.skorBiaya);
        }
        current = current->next;
    }

    bool constant = false;
    scorePotensiPenghematanKwh(0.0, potensi.minValue, potensi.maxValue, constant);
    if (constant) result.notes.push_back("Indikator potensi_penghematan_kwh max==min: skor 50.");
    scoreKesenjanganTargetPersen(0.0, gap.minValue, gap.maxValue, constant);
    if (constant) result.notes.push_back("Indikator kesenjangan_target max==min: skor 50.");
    scoreBiayaEnergiRp(0.0, biaya.minValue, biaya.maxValue, constant);
    if (constant) result.notes.push_back("Indikator biaya_energi_rp max==min: skor 50.");

    return result;
}

ScoreResult calculateScores(LinkedList& list, const ScoreParams& params) {
    ScoreResult result;

    MinMax daya;
    MinMax durasi;
    MinMax frekuensi;
    MinMax potensi;
    MinMax gap;
    MinMax biaya;

    // Pass 1: validasi status, hitung turunan M2, kumpulkan min/max hanya dari VALID.
    Node* current = list.head();
    while (current != nullptr) {
        Candidate& c = current->data;
        std::string reason;
        c.status = validateCandidate(c, reason);
        c.alasan = reason;

        if (c.status == CandidateStatus::Valid) {
            ++result.validCount;

            const double baseline = computeBaselineKwh(c.dayaWatt, c.durasiJamPerHari, params.hariPerPeriode);
            const double setelah = computeEnergiSetelahKwh(baseline, c.realisasiPenghematanPersen);
            c.potensiPenghematanKwh = computePotensiPenghematanKwh(baseline, c.realisasiPenghematanPersen);
            c.kesenjanganTargetPersen = computeKesenjanganTargetPersen(c.targetPenghematanPersen, c.realisasiPenghematanPersen);
            c.biayaEnergiRp = computeBiayaEnergiRp(setelah, params.tarifRpPerKwh);

            includeValue(daya, c.dayaWatt);
            includeValue(durasi, c.durasiJamPerHari);
            includeValue(frekuensi, c.frekuensiKaliPerHari);
            includeValue(potensi, c.potensiPenghematanKwh);
            includeValue(gap, c.kesenjanganTargetPersen);
            includeValue(biaya, c.biayaEnergiRp);
        } else if (c.status == CandidateStatus::DataIncomplete) {
            ++result.incompleteCount;
        } else {
            ++result.invalidCount;
        }

        current = current->next;
    }

    if (result.validCount == 0) {
        result.notes.push_back("Tidak ada record VALID; normalisasi/ranking tidak dilakukan.");
        return result;
    }

    // Pass 2: normalisasi dan agregasi untuk record VALID.
    current = list.head();
    while (current != nullptr) {
        Candidate& c = current->data;
        if (c.status == CandidateStatus::Valid) {
            bool constant = false;
            bool anyConstant = false;

            c.skorDaya = scoreDayaWatt(c.dayaWatt, daya.minValue, daya.maxValue, constant);
            anyConstant = anyConstant || constant;
            c.skorDurasi = scoreDurasiJamPerHari(c.durasiJamPerHari, durasi.minValue, durasi.maxValue, constant);
            anyConstant = anyConstant || constant;
            c.skorFrekuensi = scoreFrekuensiKaliPerHari(c.frekuensiKaliPerHari, frekuensi.minValue, frekuensi.maxValue, constant);
            anyConstant = anyConstant || constant;

            c.skorPotensi = scorePotensiPenghematanKwh(c.potensiPenghematanKwh, potensi.minValue, potensi.maxValue, constant);
            anyConstant = anyConstant || constant;
            c.skorGap = scoreKesenjanganTargetPersen(c.kesenjanganTargetPersen, gap.minValue, gap.maxValue, constant);
            anyConstant = anyConstant || constant;
            c.skorBiaya = scoreBiayaEnergiRp(c.biayaEnergiRp, biaya.minValue, biaya.maxValue, constant);
            anyConstant = anyConstant || constant;

            c.m1 = aggregateM1(c.skorDaya, c.skorDurasi, c.skorFrekuensi);
            c.m2 = aggregateM2(c.skorPotensi, c.skorGap, c.skorBiaya);
            c.skorAkhir = (0.50 * c.m1) + (0.50 * c.m2);

            (void)anyConstant;
        }
        current = current->next;
    }

    // Catat indikator yang max==min (aturan: skor 50).
    bool constant = false;
    scoreCost(0.0, daya.minValue, daya.maxValue, constant);
    if (constant) result.notes.push_back("Indikator daya_watt max==min: skor 50.");
    scoreCost(0.0, durasi.minValue, durasi.maxValue, constant);
    if (constant) result.notes.push_back("Indikator durasi_jam_per_hari max==min: skor 50.");
    scoreCost(0.0, frekuensi.minValue, frekuensi.maxValue, constant);
    if (constant) result.notes.push_back("Indikator frekuensi_kali_per_hari max==min: skor 50.");
    scoreBenefit(0.0, potensi.minValue, potensi.maxValue, constant);
    if (constant) result.notes.push_back("Indikator potensi_penghematan_kwh max==min: skor 50.");
    scoreCost(0.0, gap.minValue, gap.maxValue, constant);
    if (constant) result.notes.push_back("Indikator kesenjangan_target max==min: skor 50.");
    scoreCost(0.0, biaya.minValue, biaya.maxValue, constant);
    if (constant) result.notes.push_back("Indikator biaya_energi_rp max==min: skor 50.");

    return result;
}

} // namespace k02
