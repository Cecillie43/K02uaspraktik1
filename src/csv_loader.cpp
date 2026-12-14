#include "csv_loader.h"

#include <cmath>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace k02 {

namespace {

const int kExpectedFieldCount = 12;

const char* const kExpectedHeader[kExpectedFieldCount] = {
    "id",
    "nama_peralatan",
    "daya_watt",
    "durasi_jam_per_hari",
    "frekuensi_kali_per_hari",
    "target_penghematan_persen",
    "realisasi_penghematan_persen",
    "hari_per_periode",
    "tarif_rp_per_kwh",
    "status",
    "data_origin",
    "seed",
};

std::string trim(const std::string& text) {
    const std::size_t begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }
    const std::size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

// Parser CSV sederhana yang mendukung field berkuot ("...").
// Kuot ganda di dalam field berkuot ("") dibaca sebagai satu kuot.
std::vector<std::string> splitCsvLine(const std::string& line, bool& malformed) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;
    malformed = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(ch);
            }
        } else if (ch == '"') {
            inQuotes = true;
        } else if (ch == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    if (inQuotes) {
        malformed = true;
    }
    fields.push_back(current);
    return fields;
}

bool parseDoubleField(const std::string& text, double& value) {
    const std::string trimmed = trim(text);
    if (trimmed.empty()) {
        value = std::numeric_limits<double>::quiet_NaN();
        return true;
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

bool parseIntField(const std::string& text, int& value) {
    const std::string trimmed = trim(text);
    if (trimmed.empty()) {
        value = -1;
        return true;
    }
    try {
        std::size_t position = 0;
        const int parsed = std::stoi(trimmed, &position);
        if (position != trimmed.size()) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool headerMatches(const std::vector<std::string>& header) {
    if (static_cast<int>(header.size()) != kExpectedFieldCount) {
        return false;
    }
    for (int i = 0; i < kExpectedFieldCount; ++i) {
        if (trim(header[i]) != kExpectedHeader[i]) {
            return false;
        }
    }
    return true;
}

}

CsvLoadResult loadCandidatesFromCsv(const std::string& path, LinkedList& list) {
    CsvLoadResult result;

    std::ifstream input(path);
    if (!input) {
        result.fatal = true;
        result.fatalMessage = "tidak dapat membuka file: " + path;
        return result;
    }

    std::string line;
    if (!std::getline(input, line)) {
        result.fatal = true;
        result.fatalMessage = "file kosong atau header tidak ditemukan: " + path;
        return result;
    }

    bool headerMalformed = false;
    std::vector<std::string> header = splitCsvLine(line, headerMalformed);
    if (headerMalformed) {
        result.fatal = true;
        result.fatalMessage = "header CSV tidak valid (kuot tidak tertutup)";
        return result;
    }
    if (!header.empty()) {
        std::string& first = header[0];
        if (first.size() >= 3
            && static_cast<unsigned char>(first[0]) == 0xEF
            && static_cast<unsigned char>(first[1]) == 0xBB
            && static_cast<unsigned char>(first[2]) == 0xBF) {
            first.erase(0, 3);
        }
    }
    if (!headerMatches(header)) {
        result.fatal = true;
        result.fatalMessage = "header tidak sesuai (harus 12 kolom dataset K02)";
        return result;
    }

    int lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;

        if (trim(line).empty()) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber) + ": baris kosong dilewati");
            continue;
        }

        bool malformed = false;
        const std::vector<std::string> fields = splitCsvLine(line, malformed);
        if (malformed) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber)
                                    + ": format CSV tidak valid (kuot tidak tertutup)");
            continue;
        }
        if (static_cast<int>(fields.size()) != kExpectedFieldCount) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber)
                                    + ": jumlah kolom " + std::to_string(fields.size())
                                    + ", harus 12");
            continue;
        }

        Candidate candidate;
        candidate.id = trim(fields[0]);
        candidate.nama = trim(fields[1]);
        candidate.dataOrigin = trim(fields[10]);

        if (candidate.id.empty()) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber) + ": id kosong");
            continue;
        }

        bool statusOk = false;
        statusFromString(trim(fields[9]), statusOk);
        if (!statusOk) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber)
                                    + ": status tidak dikenal '" + trim(fields[9]) + "'");
            continue;
        }

        bool parseOk = true;
        std::string parseError;

        if (!parseDoubleField(fields[2], candidate.dayaWatt)) {
            parseOk = false;
            parseError = "daya_watt bukan angka";
        } else if (!parseDoubleField(fields[3], candidate.durasiJamPerHari)) {
            parseOk = false;
            parseError = "durasi_jam_per_hari bukan angka";
        } else if (!parseDoubleField(fields[4], candidate.frekuensiKaliPerHari)) {
            parseOk = false;
            parseError = "frekuensi_kali_per_hari bukan angka";
        } else if (!parseDoubleField(fields[5], candidate.targetPenghematanPersen)) {
            parseOk = false;
            parseError = "target_penghematan_persen bukan angka";
        } else if (!parseDoubleField(fields[6], candidate.realisasiPenghematanPersen)) {
            parseOk = false;
            parseError = "realisasi_penghematan_persen bukan angka";
        } else if (!parseIntField(fields[7], candidate.hariPerPeriode)) {
            parseOk = false;
            parseError = "hari_per_periode bukan integer";
        } else if (!parseDoubleField(fields[8], candidate.tarifRpPerKwh)) {
            parseOk = false;
            parseError = "tarif_rp_per_kwh bukan angka";
        } else if (!parseIntField(fields[11], candidate.seed)) {
            parseOk = false;
            parseError = "seed bukan integer";
        }

        if (!parseOk) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber) + ": " + parseError);
            continue;
        }

        std::string reason;
        candidate.status = validateCandidate(candidate, reason);
        candidate.alasan = reason;

        if (!list.insertBack(candidate)) {
            ++result.skipped;
            result.errors.push_back("baris " + std::to_string(lineNumber)
                                    + ": id duplikat '" + candidate.id + "'");
            continue;
        }

        ++result.loaded;
    }

    return result;
}

}
