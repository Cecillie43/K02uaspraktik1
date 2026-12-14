#pragma once

#include <limits>
#include <string>

namespace k02 {

enum class CandidateStatus { Valid, DataIncomplete, Invalid };

std::string statusToString(CandidateStatus status);
CandidateStatus statusFromString(const std::string& text, bool& ok);

struct Candidate {
    std::string id;
    std::string nama;
    double dayaWatt = std::numeric_limits<double>::quiet_NaN();
    double durasiJamPerHari = std::numeric_limits<double>::quiet_NaN();
    double frekuensiKaliPerHari = std::numeric_limits<double>::quiet_NaN();
    double targetPenghematanPersen = std::numeric_limits<double>::quiet_NaN();
    double realisasiPenghematanPersen = std::numeric_limits<double>::quiet_NaN();
    int hariPerPeriode = -1;
    double tarifRpPerKwh = std::numeric_limits<double>::quiet_NaN();
    CandidateStatus status = CandidateStatus::DataIncomplete;
    std::string alasan;
    std::string dataOrigin;
    int seed = -1;

    // Turunan M2 (kWh/bulan, % poin, Rp/bulan) - diisi saat hitung skor
    double potensiPenghematanKwh = std::numeric_limits<double>::quiet_NaN();
    double kesenjanganTargetPersen = std::numeric_limits<double>::quiet_NaN();
    double biayaEnergiRp = std::numeric_limits<double>::quiet_NaN();

    // Skor indikator (0-100), presisi internal
    double skorDaya = std::numeric_limits<double>::quiet_NaN();
    double skorDurasi = std::numeric_limits<double>::quiet_NaN();
    double skorFrekuensi = std::numeric_limits<double>::quiet_NaN();
    double skorPotensi = std::numeric_limits<double>::quiet_NaN();
    double skorGap = std::numeric_limits<double>::quiet_NaN();
    double skorBiaya = std::numeric_limits<double>::quiet_NaN();

    // Agregasi
    double m1 = std::numeric_limits<double>::quiet_NaN();
    double m2 = std::numeric_limits<double>::quiet_NaN();
    double skorAkhir = std::numeric_limits<double>::quiet_NaN();
};

CandidateStatus validateCandidate(const Candidate& candidate, std::string& reason);

}
