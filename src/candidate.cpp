#include "candidate.h"

#include <cmath>

namespace k02 {

std::string statusToString(CandidateStatus status) {
    switch (status) {
        case CandidateStatus::Valid:
            return "VALID";
        case CandidateStatus::DataIncomplete:
            return "DATA_INCOMPLETE";
        case CandidateStatus::Invalid:
            return "INVALID";
    }
    return "INVALID";
}

CandidateStatus statusFromString(const std::string& text, bool& ok) {
    ok = true;
    if (text == "VALID") {
        return CandidateStatus::Valid;
    }
    if (text == "DATA_INCOMPLETE") {
        return CandidateStatus::DataIncomplete;
    }
    if (text == "INVALID") {
        return CandidateStatus::Invalid;
    }
    ok = false;
    return CandidateStatus::Invalid;
}

CandidateStatus validateCandidate(const Candidate& candidate, std::string& reason) {
    reason.clear();

    if (candidate.id.empty()) {
        reason = "id kosong";
        return CandidateStatus::DataIncomplete;
    }
    if (candidate.nama.empty()) {
        reason = "nama_peralatan kosong";
        return CandidateStatus::DataIncomplete;
    }
    if (candidate.dataOrigin.empty()) {
        reason = "data_origin kosong";
        return CandidateStatus::DataIncomplete;
    }
    if (candidate.hariPerPeriode < 0) {
        reason = "hari_per_periode tidak diketahui";
        return CandidateStatus::DataIncomplete;
    }
    if (candidate.seed < 0) {
        reason = "seed tidak diketahui";
        return CandidateStatus::DataIncomplete;
    }

    const double numericValues[] = {
        candidate.dayaWatt,
        candidate.durasiJamPerHari,
        candidate.frekuensiKaliPerHari,
        candidate.targetPenghematanPersen,
        candidate.realisasiPenghematanPersen,
        candidate.tarifRpPerKwh,
    };
    const char* numericNames[] = {
        "daya_watt",
        "durasi_jam_per_hari",
        "frekuensi_kali_per_hari",
        "target_penghematan_persen",
        "realisasi_penghematan_persen",
        "tarif_rp_per_kwh",
    };

    for (int i = 0; i < 6; ++i) {
        if (std::isnan(numericValues[i])) {
            reason = std::string(numericNames[i]) + " tidak diketahui";
            return CandidateStatus::DataIncomplete;
        }
    }

    for (int i = 0; i < 6; ++i) {
        if (!std::isfinite(numericValues[i])) {
            reason = std::string(numericNames[i]) + " bukan angka valid";
            return CandidateStatus::Invalid;
        }
    }

    if (candidate.dayaWatt < 1.0 || candidate.dayaWatt > 100000.0) {
        reason = "daya_watt di luar rentang 1..100000";
        return CandidateStatus::Invalid;
    }
    if (candidate.durasiJamPerHari < 0.0 || candidate.durasiJamPerHari > 24.0) {
        reason = "durasi_jam_per_hari di luar rentang 0..24";
        return CandidateStatus::Invalid;
    }
    if (candidate.frekuensiKaliPerHari < 0.0 || candidate.frekuensiKaliPerHari > 1000.0) {
        reason = "frekuensi_kali_per_hari di luar rentang 0..1000";
        return CandidateStatus::Invalid;
    }
    if (candidate.targetPenghematanPersen < 0.0 || candidate.targetPenghematanPersen > 100.0) {
        reason = "target_penghematan_persen di luar rentang 0..100";
        return CandidateStatus::Invalid;
    }
    if (candidate.realisasiPenghematanPersen < 0.0
        || candidate.realisasiPenghematanPersen > 100.0) {
        reason = "realisasi_penghematan_persen di luar rentang 0..100";
        return CandidateStatus::Invalid;
    }
    if (candidate.hariPerPeriode < 1 || candidate.hariPerPeriode > 366) {
        reason = "hari_per_periode di luar rentang 1..366";
        return CandidateStatus::Invalid;
    }
    if (candidate.tarifRpPerKwh <= 0.0) {
        reason = "tarif_rp_per_kwh harus positif";
        return CandidateStatus::Invalid;
    }
    if (candidate.dataOrigin != "SYNTHETIC") {
        reason = "data_origin harus SYNTHETIC";
        return CandidateStatus::Invalid;
    }

    // Field turunan/Skor boleh NaN sebelum dihitung; tidak menentukan status input.

    return CandidateStatus::Valid;
}

}
