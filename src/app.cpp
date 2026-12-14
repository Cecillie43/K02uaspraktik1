#include "app.h"

#include "csv_loader.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

namespace k02 {

namespace {

const char* const kCsvHeader =
    "id,nama_peralatan,daya_watt,durasi_jam_per_hari,frekuensi_kali_per_hari,"
    "target_penghematan_persen,realisasi_penghematan_persen,hari_per_periode,"
    "tarif_rp_per_kwh,status,data_origin,seed";

bool promptLine(std::istream& in, std::ostream& out, const std::string& prompt,
                std::string& line) {
    out << prompt;
    out.flush();
    if (!std::getline(in, line)) {
        out << '\n';
        return false;
    }
    return true;
}

bool readOptionalDouble(std::istream& in, std::ostream& out, const std::string& prompt,
                        const std::string& label, double fallback, double& value,
                        std::string& error) {
    std::string line;
    if (!promptLine(in, out, prompt, line)) {
        return false;
    }
    if (trimText(line).empty()) {
        value = fallback;
        return true;
    }
    double parsed = 0.0;
    if (!parseDoubleStrict(line, parsed)) {
        error = label + " harus berupa angka (atau kosong)";
        return false;
    }
    value = parsed;
    return true;
}

bool readOptionalInt(std::istream& in, std::ostream& out, const std::string& prompt,
                     const std::string& label, int fallback, int& value,
                     std::string& error) {
    std::string line;
    if (!promptLine(in, out, prompt, line)) {
        return false;
    }
    if (trimText(line).empty()) {
        value = fallback;
        return true;
    }
    int parsed = 0;
    if (!parseIntStrict(line, parsed)) {
        error = label + " harus berupa bilangan bulat (atau kosong)";
        return false;
    }
    value = parsed;
    return true;
}

double nanValue() {
    return std::numeric_limits<double>::quiet_NaN();
}

std::string formatNumber(double value) {
    if (std::isnan(value)) {
        return "-";
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

// Escaping CSV: bungkus dengan kuot bila memuat koma/kuot/baris baru,
// dan gandakan kuot di dalam field.
std::string csvEscape(const std::string& value) {
    const bool needsQuote = value.find_first_of(",\"\n\r") != std::string::npos;
    if (!needsQuote) {
        return value;
    }
    std::string escaped = "\"";
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"') {
            escaped += "\"\"";
        } else {
            escaped.push_back(value[i]);
        }
    }
    escaped += "\"";
    return escaped;
}

bool readNewCandidate(std::istream& in, std::ostream& out, Candidate& candidate,
                      std::string& error) {
    error.clear();
    Candidate fresh;

    std::string line;
    if (!promptLine(in, out, "ID: ", line)) {
        return false;
    }
    fresh.id = trimText(line);
    if (fresh.id.empty()) {
        error = "ID tidak boleh kosong";
        return false;
    }

    if (!promptLine(in, out, "Nama peralatan: ", line)) {
        return false;
    }
    fresh.nama = trimText(line);
    if (fresh.nama.empty()) {
        error = "Nama peralatan tidak boleh kosong";
        return false;
    }
    if (fresh.nama.find('\n') != std::string::npos
        || fresh.nama.find('\r') != std::string::npos) {
        error = "Nama peralatan tidak boleh memuat baris baru";
        return false;
    }

    const double nan = nanValue();
    if (!readOptionalDouble(in, out, "Daya (Watt, kosong=DATA_INCOMPLETE): ",
                            "Daya", nan, fresh.dayaWatt, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out, "Durasi (jam/hari, kosong=DATA_INCOMPLETE): ",
                            "Durasi", nan, fresh.durasiJamPerHari, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out, "Frekuensi (kali/hari, kosong=DATA_INCOMPLETE): ",
                            "Frekuensi", nan, fresh.frekuensiKaliPerHari, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out, "Target penghematan (%, kosong=DATA_INCOMPLETE): ",
                            "Target penghematan", nan, fresh.targetPenghematanPersen, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out, "Realisasi penghematan (%, kosong=DATA_INCOMPLETE): ",
                            "Realisasi penghematan", nan, fresh.realisasiPenghematanPersen, error)) {
        return false;
    }
    if (!readOptionalInt(in, out, "Hari per periode (kosong=DATA_INCOMPLETE): ",
                         "Hari per periode", -1, fresh.hariPerPeriode, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out, "Tarif listrik (Rp/kWh, kosong=DATA_INCOMPLETE): ",
                            "Tarif listrik", nan, fresh.tarifRpPerKwh, error)) {
        return false;
    }
    if (!readOptionalInt(in, out, "Seed (kosong=DATA_INCOMPLETE): ",
                         "Seed", -1, fresh.seed, error)) {
        return false;
    }

    fresh.dataOrigin = "SYNTHETIC";
    fresh.status = validateCandidate(fresh, fresh.alasan);

    candidate = fresh;
    return true;
}

bool readUpdatedCandidate(std::istream& in, std::ostream& out, const Candidate& existing,
                          Candidate& updated, std::string& error) {
    error.clear();
    Candidate result = existing;
    std::string line;

    if (!promptLine(in, out, "Nama peralatan [" + existing.nama + "]: ", line)) {
        return false;
    }
    if (!trimText(line).empty()) {
        const std::string value = trimText(line);
        if (value.find('\n') != std::string::npos || value.find('\r') != std::string::npos) {
            error = "Nama peralatan tidak boleh memuat baris baru";
            return false;
        }
        result.nama = value;
    }

    if (!readOptionalDouble(in, out,
                            "Daya [" + formatNumber(existing.dayaWatt) + "]: ",
                            "Daya", existing.dayaWatt, result.dayaWatt, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out,
                            "Durasi [" + formatNumber(existing.durasiJamPerHari) + "]: ",
                            "Durasi", existing.durasiJamPerHari, result.durasiJamPerHari, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out,
                            "Frekuensi [" + formatNumber(existing.frekuensiKaliPerHari) + "]: ",
                            "Frekuensi", existing.frekuensiKaliPerHari,
                            result.frekuensiKaliPerHari, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out,
                            "Target penghematan ["
                                + formatNumber(existing.targetPenghematanPersen) + "]: ",
                            "Target penghematan", existing.targetPenghematanPersen,
                            result.targetPenghematanPersen, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out,
                            "Realisasi penghematan ["
                                + formatNumber(existing.realisasiPenghematanPersen) + "]: ",
                            "Realisasi penghematan", existing.realisasiPenghematanPersen,
                            result.realisasiPenghematanPersen, error)) {
        return false;
    }
    if (!readOptionalInt(in, out,
                         "Hari per periode [" + std::to_string(existing.hariPerPeriode) + "]: ",
                         "Hari per periode", existing.hariPerPeriode,
                         result.hariPerPeriode, error)) {
        return false;
    }
    if (!readOptionalDouble(in, out,
                            "Tarif listrik [" + formatNumber(existing.tarifRpPerKwh) + "]: ",
                            "Tarif listrik", existing.tarifRpPerKwh,
                            result.tarifRpPerKwh, error)) {
        return false;
    }
    if (!readOptionalInt(in, out,
                         "Seed [" + std::to_string(existing.seed) + "]: ",
                         "Seed", existing.seed, result.seed, error)) {
        return false;
    }

    result.id = existing.id;
    result.dataOrigin = "SYNTHETIC";
    result.status = validateCandidate(result, result.alasan);

    updated = result;
    return true;
}

void printMenu(std::ostream& out) {
    out << "\n=== K02 Pemantauan & Optimalisasi Konsumsi Energi ===\n"
        << " 1. Tambah record\n"
        << " 2. Tampil semua record\n"
        << " 3. Ubah record\n"
        << " 4. Hapus record\n"
        << " 5. Hitung skor M1/M2/S\n"
        << " 6. Tampilkan ranking\n"
        << " 7. Cari record\n"
        << " 8. Riwayat aksi (Stack LIFO) + Undo\n"
        << " 9. Simpan ke CSV\n"
        << "10. Muat dari CSV\n"
        << "11. Keluar\n"
        << "Pilihan: ";
}

void handleAdd(std::istream& in, std::ostream& out, AppState& state) {
    out << "\n-- Tambah record --\n";
    Candidate candidate;
    std::string error;
    if (!readNewCandidate(in, out, candidate, error)) {
        if (!error.empty()) {
            out << "Gagal: " << error << '\n';
        } else {
            out << "Input berakhir sebelum record selesai.\n";
        }
        return;
    }
    std::string message;
    if (addCandidateFromInput(state, candidate, message)) {
        out << "OK: " << message << '\n';
    } else {
        out << "Gagal: " << message << '\n';
    }
}

void handleUpdate(std::istream& in, std::ostream& out, AppState& state) {
    if (state.list.empty()) {
        out << "List kosong: tidak ada record untuk diubah.\n";
        return;
    }
    out << "\n-- Ubah record --\n";
    std::string line;
    if (!promptLine(in, out, "ID yang diubah: ", line)) {
        out << "Input berakhir.\n";
        return;
    }
    const std::string id = trimText(line);
    if (id.empty()) {
        out << "Gagal: ID tidak boleh kosong.\n";
        return;
    }
    const Node* node = state.list.findById(id);
    if (node == nullptr) {
        out << "Gagal: ID '" << id << "' tidak ditemukan.\n";
        return;
    }
    Candidate updated;
    std::string error;
    if (!readUpdatedCandidate(in, out, node->data, updated, error)) {
        if (!error.empty()) {
            out << "Gagal: " << error << '\n';
        } else {
            out << "Input berakhir sebelum perubahan selesai.\n";
        }
        return;
    }
    std::string message;
    if (updateCandidateFromInput(state, id, updated, message)) {
        out << "OK: " << message << '\n';
    } else {
        out << "Gagal: " << message << '\n';
    }
}

void handleDelete(std::istream& in, std::ostream& out, AppState& state) {
    if (state.list.empty()) {
        out << "List kosong: tidak ada record untuk dihapus.\n";
        return;
    }
    out << "\n-- Hapus record --\n";
    std::string line;
    if (!promptLine(in, out, "ID yang dihapus: ", line)) {
        out << "Input berakhir.\n";
        return;
    }
    const std::string id = trimText(line);
    if (id.empty()) {
        out << "Gagal: ID tidak boleh kosong.\n";
        return;
    }
    std::string message;
    if (removeCandidateById(state, id, message)) {
        out << "OK: " << message << '\n';
    } else {
        out << "Gagal: " << message << '\n';
    }
}

void handleScore(std::ostream& out, AppState& state) {
    out << "\n-- Hitung skor --\n";
    ScoreResult result = calculateScores(state.list, state.params);
    state.hasScores = true;
    printScoreBreakdown(state.list, result, out);
}

void handleRanking(std::ostream& out, AppState& state) {
    out << "\n-- Ranking --\n";
    ScoreResult result;
    std::vector<RankedEntry> ranking = showRanking(state.list, state.params, result);
    state.hasScores = true;
    printRankingTable(ranking, result, out);
}

void handleSearch(std::istream& in, std::ostream& out, AppState& state) {
    if (state.list.empty()) {
        out << "List kosong: tidak ada record untuk dicari.\n";
        return;
    }
    out << "\n-- Cari record --\n"
        << "Mode (1=ID, 2=nama): ";
    std::string line;
    if (!std::getline(in, line)) {
        out << "\nInput berakhir.\n";
        return;
    }
    int mode = 0;
    if (!parseIntStrict(line, mode) || (mode != 1 && mode != 2)) {
        out << "Mode pencarian tidak valid (gunakan 1 atau 2).\n";
        return;
    }

    if (!promptLine(in, out, (mode == 1) ? "ID: " : "Kata kunci nama: ", line)) {
        out << "Input berakhir.\n";
        return;
    }
    const std::string key = trimText(line);
    if (key.empty()) {
        out << "Kata kunci tidak boleh kosong.\n";
        return;
    }

    if (mode == 1) {
        const Node* found = linearSearchById(state.list, key);
        if (found == nullptr) {
            out << "Tidak ditemukan record dengan ID '" << key << "'.\n";
        } else {
            out << "Ditemukan 1 record:\n";
            printCandidateDetail(found->data, out);
        }
    } else {
        const std::vector<const Node*> matches = linearSearchByName(state.list, key);
        if (matches.empty()) {
            out << "Tidak ditemukan record dengan nama memuat '" << key << "'.\n";
        } else {
            out << "Ditemukan " << matches.size() << " record:\n";
            for (std::size_t i = 0; i < matches.size(); ++i) {
                printCandidateDetail(matches[i]->data, out);
            }
        }
    }
}

void handleHistoryUndo(std::istream& in, std::ostream& out, AppState& state) {
    out << "\n-- Riwayat aksi (Stack LIFO, terbaru lebih dulu) --\n";
    const std::vector<ActionRecord> items = state.undoStack.snapshotTopDown();
    if (items.empty()) {
        out << "Belum ada aksi yang dapat di-undo.\n";
        return;
    }

    out << "Kedalaman stack: " << state.undoStack.size() << "/"
        << state.undoStack.capacity() << '\n';
    for (std::size_t i = 0; i < items.size(); ++i) {
        out << (i + 1) << ". [" << actionTypeToString(items[i].type) << "] "
            << items[i].description << '\n';
    }

    std::string line;
    if (!promptLine(in, out, "Undo aksi terakhir? (y/n): ", line)) {
        out << "Input berakhir.\n";
        return;
    }
    const std::string answer = toLowerAscii(trimText(line));
    if (answer != "y" && answer != "ya") {
        out << "Undo dilewati.\n";
        return;
    }

    std::string message;
    if (undoLastAction(state, message)) {
        out << "OK: " << message << '\n';
    } else {
        out << "Gagal: " << message << '\n';
    }
}

void handleSave(std::istream& in, std::ostream& out, AppState& state) {
    out << "\n-- Simpan CSV --\n";
    std::string line;
    if (!promptLine(in, out, "Path [" + state.savePath + "]: ", line)) {
        out << "Input berakhir.\n";
        return;
    }
    const std::string path = trimText(line).empty() ? state.savePath : trimText(line);
    std::string message;
    if (saveCandidatesCsv(state.list, path, message)) {
        state.savePath = path;
        out << "OK: " << message << '\n';
    } else {
        out << "Gagal: " << message << '\n';
    }
}

void handleLoad(std::istream& in, std::ostream& out, AppState& state) {
    out << "\n-- Muat CSV --\n";
    std::string line;
    if (!promptLine(in, out, "Path [" + state.datasetPath + "]: ", line)) {
        out << "Input berakhir.\n";
        return;
    }
    const std::string path = trimText(line).empty() ? state.datasetPath : trimText(line);
    std::string message;
    if (loadCandidatesCsvTransactional(path, state, message)) {
        state.datasetPath = path;
        out << "OK: " << message << '\n';
    } else {
        out << "Gagal: " << message << '\n';
    }
}

} // namespace

std::string trimText(const std::string& text) {
    const std::size_t begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }
    const std::size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

bool parseDoubleStrict(const std::string& text, double& value) {
    const std::string trimmed = trimText(text);
    if (trimmed.empty()) {
        return false;
    }
    try {
        std::size_t position = 0;
        const double parsed = std::stod(trimmed, &position);
        if (position != trimmed.size() || !std::isfinite(parsed)) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseIntStrict(const std::string& text, int& value) {
    const std::string trimmed = trimText(text);
    if (trimmed.empty()) {
        return false;
    }
    try {
        std::size_t position = 0;
        const long parsed = std::stol(trimmed, &position);
        if (position != trimmed.size() || parsed < std::numeric_limits<int>::min()
            || parsed > std::numeric_limits<int>::max()) {
            return false;
        }
        value = static_cast<int>(parsed);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool undoLastAction(AppState& state, std::string& message) {
    ActionRecord record;
    if (!state.undoStack.pop(record)) {
        message = "tidak ada aksi untuk di-undo";
        return false;
    }

    switch (record.type) {
        case ActionType::Add:
            if (!state.list.removeById(record.id)) {
                message = "undo ADD gagal: record " + record.id + " sudah tidak ada";
                return false;
            }
            message = "undo ADD: record " + record.id + " dihapus";
            break;
        case ActionType::Update:
            if (!state.list.updateById(record.id, record.before)) {
                message = "undo UPDATE gagal: record " + record.id + " tidak ditemukan";
                return false;
            }
            message = "undo UPDATE: record " + record.id + " dikembalikan";
            break;
        case ActionType::Delete:
            if (!state.list.insertBack(record.before)) {
                message = "undo DELETE gagal: ID " + record.id + " sudah ada";
                return false;
            }
            message = "undo DELETE: record " + record.id + " dikembalikan (di akhir list)";
            break;
    }

    state.hasScores = false;
    return true;
}

bool addCandidateFromInput(AppState& state, const Candidate& candidate, std::string& message) {
    if (candidate.id.empty()) {
        message = "ID tidak boleh kosong";
        return false;
    }
    Candidate copy = candidate;
    copy.status = validateCandidate(copy, copy.alasan);
    if (!state.list.insertBack(copy)) {
        message = "ID '" + copy.id + "' sudah ada (duplikat)";
        return false;
    }
    state.hasScores = false;
    message = "record " + copy.id + " ditambahkan dengan status "
              + statusToString(copy.status);

    ActionRecord action;
    action.type = ActionType::Add;
    action.id = copy.id;
    action.description = "ADD record " + copy.id + " (" + copy.nama + ")";
    if (!state.undoStack.push(action)) {
        message += " [riwayat undo penuh]";
    }
    return true;
}

bool updateCandidateFromInput(AppState& state, const std::string& id,
                              const Candidate& updated, std::string& message) {
    Node* node = state.list.findById(id);
    if (node == nullptr) {
        message = "ID '" + id + "' tidak ditemukan";
        return false;
    }
    const Candidate before = node->data;
    Candidate copy = updated;
    copy.id = id;
    copy.status = validateCandidate(copy, copy.alasan);
    if (!state.list.updateById(id, copy)) {
        message = "gagal memperbarui record";
        return false;
    }
    state.hasScores = false;
    message = "record " + id + " diperbarui (status " + statusToString(copy.status) + ")";

    ActionRecord action;
    action.type = ActionType::Update;
    action.id = id;
    action.before = before;
    action.description = "UPDATE record " + id + " (" + before.nama + " -> " + copy.nama + ")";
    if (!state.undoStack.push(action)) {
        message += " [riwayat undo penuh]";
    }
    return true;
}

bool removeCandidateById(AppState& state, const std::string& id, std::string& message) {
    const Node* node = state.list.findById(id);
    if (node == nullptr) {
        message = "ID '" + id + "' tidak ditemukan";
        return false;
    }
    const Candidate before = node->data;
    if (!state.list.removeById(id)) {
        message = "ID '" + id + "' tidak ditemukan";
        return false;
    }
    state.hasScores = false;
    message = "record " + id + " dihapus";

    ActionRecord action;
    action.type = ActionType::Delete;
    action.id = id;
    action.before = before;
    action.description = "DELETE record " + id + " (" + before.nama + ")";
    if (!state.undoStack.push(action)) {
        message += " [riwayat undo penuh]";
    }
    return true;
}

void printCandidateTable(const LinkedList& list, std::ostream& out) {
    if (list.empty()) {
        out << "List kosong.\n";
        return;
    }
    out << std::fixed << std::setprecision(2);
    out << "ID | Nama | Daya(W) | Durasi(j/h) | Frek(k/h) | Target(%) | Realisasi(%) | Status\n";
    list.forEach([&out](const Candidate& c) {
        out << c.id << " | " << c.nama << " | " << formatNumber(c.dayaWatt) << " | "
            << formatNumber(c.durasiJamPerHari) << " | "
            << formatNumber(c.frekuensiKaliPerHari) << " | "
            << formatNumber(c.targetPenghematanPersen) << " | "
            << formatNumber(c.realisasiPenghematanPersen) << " | "
            << statusToString(c.status) << '\n';
    });
}

void printCandidateDetail(const Candidate& candidate, std::ostream& out) {
    out << std::fixed << std::setprecision(2);
    out << "  ID: " << candidate.id << '\n'
        << "  Nama: " << candidate.nama << '\n'
        << "  Daya: " << formatNumber(candidate.dayaWatt) << " W\n"
        << "  Durasi: " << formatNumber(candidate.durasiJamPerHari) << " jam/hari\n"
        << "  Frekuensi: " << formatNumber(candidate.frekuensiKaliPerHari) << " kali/hari\n"
        << "  Target penghematan: " << formatNumber(candidate.targetPenghematanPersen) << " %\n"
        << "  Realisasi penghematan: "
        << formatNumber(candidate.realisasiPenghematanPersen) << " %\n"
        << "  Hari/periode: " << candidate.hariPerPeriode << '\n'
        << "  Tarif: " << formatNumber(candidate.tarifRpPerKwh) << " Rp/kWh\n"
        << "  Status: " << statusToString(candidate.status);
    if (!candidate.alasan.empty()) {
        out << " (" << candidate.alasan << ")";
    }
    out << '\n';
    if (candidate.status == CandidateStatus::Valid) {
        out << "  M1: " << formatNumber(candidate.m1)
            << " | M2: " << formatNumber(candidate.m2)
            << " | S: " << formatNumber(candidate.skorAkhir) << '\n';
    }
}

void printScoreBreakdown(const LinkedList& list, const ScoreResult& result, std::ostream& out) {
    out << "Ringkasan: VALID=" << result.validCount
        << " DATA_INCOMPLETE=" << result.incompleteCount
        << " INVALID=" << result.invalidCount << '\n';
    for (std::size_t i = 0; i < result.notes.size(); ++i) {
        out << "Catatan: " << result.notes[i] << '\n';
    }
    if (result.validCount == 0) {
        return;
    }
    out << std::fixed << std::setprecision(2);
    out << "ID | SkorDaya | SkorDurasi | SkorFrek | M1 | SkorPotensi | SkorGap | SkorBiaya | M2 | S\n";
    list.forEach([&out](const Candidate& c) {
        if (c.status != CandidateStatus::Valid) {
            return;
        }
        out << c.id << " | " << formatNumber(c.skorDaya) << " | "
            << formatNumber(c.skorDurasi) << " | " << formatNumber(c.skorFrekuensi)
            << " | " << formatNumber(c.m1) << " | " << formatNumber(c.skorPotensi)
            << " | " << formatNumber(c.skorGap) << " | " << formatNumber(c.skorBiaya)
            << " | " << formatNumber(c.m2) << " | " << formatNumber(c.skorAkhir) << '\n';
    });
}

void printRankingTable(const std::vector<RankedEntry>& ranking, const ScoreResult& result,
                       std::ostream& out) {
    if (ranking.empty()) {
        out << "Tidak ada record VALID untuk diranking.\n";
    } else {
        out << std::fixed << std::setprecision(2);
        out << "Rank | ID | Nama | M1 | M2 | S | Kategori\n";
        for (std::size_t i = 0; i < ranking.size(); ++i) {
            const Candidate& c = ranking[i].candidate;
            out << (i + 1) << " | " << c.id << " | " << c.nama << " | "
                << formatNumber(c.m1) << " | " << formatNumber(c.m2) << " | "
                << formatNumber(c.skorAkhir) << " | " << categoryForScore(c.skorAkhir) << '\n';
        }
    }

    if (result.incompleteCount > 0 || result.invalidCount > 0) {
        out << "Record tidak masuk ranking:\n";
    }
    if (result.incompleteCount > 0) {
        out << "  DATA_INCOMPLETE (" << result.incompleteCount
            << "): tidak diskor karena data tidak lengkap.\n";
    }
    if (result.invalidCount > 0) {
        out << "  INVALID (" << result.invalidCount
            << "): tidak diskor karena nilai di luar rentang/format.\n";
    }
}

bool saveCandidatesCsv(const LinkedList& list, const std::string& path, std::string& message) {
    std::ofstream output(path);
    if (!output) {
        message = "tidak dapat membuka file untuk ditulis: " + path;
        return false;
    }

    output << kCsvHeader << '\n';
    output << std::setprecision(std::numeric_limits<double>::max_digits10);

    bool writeOk = true;
    list.forEach([&output, &writeOk](const Candidate& c) {
        output << csvEscape(c.id) << ',' << csvEscape(c.nama) << ',';
        if (std::isnan(c.dayaWatt)) output << ""; else output << c.dayaWatt;
        output << ',';
        if (std::isnan(c.durasiJamPerHari)) output << ""; else output << c.durasiJamPerHari;
        output << ',';
        if (std::isnan(c.frekuensiKaliPerHari)) output << ""; else output << c.frekuensiKaliPerHari;
        output << ',';
        if (std::isnan(c.targetPenghematanPersen)) output << ""; else output << c.targetPenghematanPersen;
        output << ',';
        if (std::isnan(c.realisasiPenghematanPersen)) output << ""; else output << c.realisasiPenghematanPersen;
        output << ',' << c.hariPerPeriode << ',';
        if (std::isnan(c.tarifRpPerKwh)) output << ""; else output << c.tarifRpPerKwh;
        output << ',' << statusToString(c.status) << ','
               << csvEscape(c.dataOrigin) << ',' << c.seed << '\n';
        if (!output) {
            writeOk = false;
        }
    });

    if (!output) {
        writeOk = false;
    }
    if (!writeOk) {
        message = "gagal menulis seluruh data ke: " + path;
        return false;
    }
    message = std::to_string(list.count()) + " record disimpan ke " + path;
    return true;
}

bool loadCandidatesCsvTransactional(const std::string& path, AppState& state,
                                    std::string& message) {
    LinkedList temporary;
    const CsvLoadResult result = loadCandidatesFromCsv(path, temporary);

    if (result.fatal) {
        message = result.fatalMessage;
        return false;
    }
    // Transactional: bila ada baris yang gagal/dilewati, batalkan seluruh load
    // dan pertahankan data aktif apa adanya.
    if (result.skipped > 0) {
        std::ostringstream oss;
        oss << "load dibatalkan: " << result.skipped << " baris tidak valid";
        if (!result.errors.empty()) {
            oss << " (" << result.errors.front() << ")";
        }
        message = oss.str();
        return false;
    }
    if (result.loaded == 0) {
        message = "tidak ada record yang berhasil dimuat dari " + path;
        return false;
    }

    state.list.clear();
    temporary.forEach([&state](const Candidate& c) {
        state.list.insertBack(c);
    });
    state.hasScores = false;
    // Dataset aktif diganti: riwayat undo lama tidak lagi relevan.
    state.undoStack.clear();

    message = std::to_string(result.loaded) + " record dimuat dari " + path;
    return true;
}

int runMenu(std::istream& in, std::ostream& out, AppState& state) {
    out << "Aplikasi K02 - Pemantauan dan Optimalisasi Konsumsi Energi\n";
    out << "Dataset default: " << state.datasetPath << '\n';

    while (true) {
        printMenu(out);
        std::string line;
        if (!std::getline(in, line)) {
            out << "\nInput berakhir (EOF). Keluar.\n";
            return 0;
        }

        const std::string trimmed = trimText(line);
        if (trimmed.empty()) {
            out << "Pilihan tidak boleh kosong.\n";
            continue;
        }

        int choice = 0;
        if (!parseIntStrict(trimmed, choice)) {
            out << "Pilihan harus berupa angka 1-11.\n";
            continue;
        }
        if (choice < 1 || choice > 11) {
            out << "Pilihan di luar rentang (1-11).\n";
            continue;
        }

        switch (choice) {
            case 1:
                handleAdd(in, out, state);
                break;
            case 2:
                out << "\n-- Daftar record --\n";
                printCandidateTable(state.list, out);
                break;
            case 3:
                handleUpdate(in, out, state);
                break;
            case 4:
                handleDelete(in, out, state);
                break;
            case 5:
                handleScore(out, state);
                break;
            case 6:
                handleRanking(out, state);
                break;
            case 7:
                handleSearch(in, out, state);
                break;
            case 8:
                handleHistoryUndo(in, out, state);
                break;
            case 9:
                handleSave(in, out, state);
                break;
            case 10:
                handleLoad(in, out, state);
                break;
            case 11:
                out << "Keluar. Terima kasih.\n";
                return 0;
            default:
                break;
        }
    }
}

} // namespace k02
