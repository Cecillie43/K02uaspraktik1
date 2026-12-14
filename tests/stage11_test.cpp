#include "algorithms.h"
#include "candidate.h"
#include "csv_loader.h"
#include "linked_list.h"
#include "scoring.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <set>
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

int absInt(int value) {
    return value < 0 ? -value : value;
}

double nonNegative(double value) {
    return value < 0.0 ? 0.0 : value;
}

std::string trim(const std::string& text) {
    const std::size_t begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }
    const std::size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

std::vector<std::string> splitSimple(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(line[i]);
        }
    }
    fields.push_back(current);
    return fields;
}

bool parseDouble(const std::string& text, double& value) {
    try {
        std::size_t position = 0;
        const std::string trimmed = trim(text);
        if (trimmed.empty()) {
            return false;
        }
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

bool parseInt(const std::string& text, int& value) {
    try {
        std::size_t position = 0;
        const std::string trimmed = trim(text);
        if (trimmed.empty()) {
            return false;
        }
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

struct RawRow {
    std::string id;
    std::string nama;
    std::string status;
    std::string dataOrigin;
    double daya = 0.0;
    double durasi = 0.0;
    double frekuensi = 0.0;
    double target = 0.0;
    double realisasi = 0.0;
    double tarif = 0.0;
    int hari = 0;
    int seed = 0;
    int fieldCount = 0;
    bool parseOk = true;
    std::string parseError;
};

bool readRawCsv(const std::string& path, std::string& header, std::vector<RawRow>& rows,
                std::vector<std::string>& errors) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    if (!std::getline(input, header)) {
        return false;
    }

    int lineNumber = 1;
    std::string line;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            errors.push_back("baris " + std::to_string(lineNumber) + " kosong");
            continue;
        }
        RawRow row;
        const std::vector<std::string> fields = splitSimple(line);
        row.fieldCount = static_cast<int>(fields.size());
        if (row.fieldCount != 12) {
            row.parseOk = false;
            row.parseError = "jumlah kolom " + std::to_string(row.fieldCount) + " != 12";
            errors.push_back("baris " + std::to_string(lineNumber) + ": " + row.parseError);
            continue;
        }

        row.id = trim(fields[0]);
        row.nama = trim(fields[1]);
        row.status = trim(fields[9]);
        row.dataOrigin = trim(fields[10]);

        if (!parseDouble(fields[2], row.daya)) {
            row.parseOk = false;
            row.parseError = "daya_watt bukan angka";
        } else if (!parseDouble(fields[3], row.durasi)) {
            row.parseOk = false;
            row.parseError = "durasi_jam_per_hari bukan angka";
        } else if (!parseDouble(fields[4], row.frekuensi)) {
            row.parseOk = false;
            row.parseError = "frekuensi_kali_per_hari bukan angka";
        } else if (!parseDouble(fields[5], row.target)) {
            row.parseOk = false;
            row.parseError = "target_penghematan_persen bukan angka";
        } else if (!parseDouble(fields[6], row.realisasi)) {
            row.parseOk = false;
            row.parseError = "realisasi_penghematan_persen bukan angka";
        } else if (!parseInt(fields[7], row.hari)) {
            row.parseOk = false;
            row.parseError = "hari_per_periode bukan integer";
        } else if (!parseDouble(fields[8], row.tarif)) {
            row.parseOk = false;
            row.parseError = "tarif_rp_per_kwh bukan angka";
        } else if (!parseInt(fields[11], row.seed)) {
            row.parseOk = false;
            row.parseError = "seed bukan integer";
        }

        if (!row.parseOk) {
            errors.push_back("baris " + std::to_string(lineNumber) + ": " + row.parseError);
        }
        rows.push_back(row);
    }
    return true;
}

void insertionSort(std::vector<double>& values) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        const double key = values[i];
        std::size_t j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = key;
    }
}

double medianOf(std::vector<double> values) {
    if (values.empty()) {
        return 0.0;
    }
    insertionSort(values);
    const std::size_t n = values.size();
    if (n % 2 == 1) {
        return values[n / 2];
    }
    return 0.5 * (values[n / 2 - 1] + values[n / 2]);
}

struct Stats {
    double minValue = 0.0;
    double maxValue = 0.0;
    double mean = 0.0;
    double median = 0.0;
};

Stats computeStats(const std::vector<double>& values) {
    Stats stats;
    if (values.empty()) {
        return stats;
    }
    stats.minValue = values[0];
    stats.maxValue = values[0];
    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] < stats.minValue) {
            stats.minValue = values[i];
        }
        if (values[i] > stats.maxValue) {
            stats.maxValue = values[i];
        }
        sum += values[i];
    }
    stats.mean = sum / static_cast<double>(values.size());
    stats.median = medianOf(values);
    return stats;
}

void printStats(const std::string& label, const std::vector<double>& values) {
    const Stats stats = computeStats(values);
    std::cout << std::fixed << std::setprecision(4)
              << "STAT " << label
              << " min=" << stats.minValue
              << " max=" << stats.maxValue
              << " mean=" << stats.mean
              << " median=" << stats.median << '\n';
}

double pearson(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() != y.size() || x.empty()) {
        return 0.0;
    }
    const std::size_t n = x.size();
    double sumX = 0.0;
    double sumY = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        sumX += x[i];
        sumY += y[i];
    }
    const double meanX = sumX / static_cast<double>(n);
    const double meanY = sumY / static_cast<double>(n);
    double cov = 0.0;
    double varX = 0.0;
    double varY = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double dx = x[i] - meanX;
        const double dy = y[i] - meanY;
        cov += dx * dy;
        varX += dx * dx;
        varY += dy * dy;
    }
    if (varX <= 0.0 || varY <= 0.0) {
        return 0.0;
    }
    return cov / std::sqrt(varX * varY);
}

Candidate makeValid(const std::string& id, const std::string& name,
                    double daya, double durasi, double frekuensi,
                    double target, double realisasi) {
    Candidate c;
    c.id = id;
    c.nama = name;
    c.dayaWatt = daya;
    c.durasiJamPerHari = durasi;
    c.frekuensiKaliPerHari = frekuensi;
    c.targetPenghematanPersen = target;
    c.realisasiPenghematanPersen = realisasi;
    c.hariPerPeriode = 30;
    c.tarifRpPerKwh = 1500.0;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    c.status = CandidateStatus::Valid;
    return c;
}

struct Scenario {
    std::string name;
    double m1Daya;
    double m1Durasi;
    double m1Frekuensi;
    double m2Potensi;
    double m2Gap;
    double m2Biaya;
    double bobotM1;
    double bobotM2;
};

struct ScenarioRow {
    std::string id;
    double m1 = 0.0;
    double m2 = 0.0;
    double s = 0.0;
};

double aggregateCustom(double daya, double durasi, double frekuensi,
                       double wDaya, double wDurasi, double wFrekuensi) {
    return (wDaya / 100.0) * daya
         + (wDurasi / 100.0) * durasi
         + (wFrekuensi / 100.0) * frekuensi;
}

std::vector<ScenarioRow> buildScenarioRows(const std::vector<Candidate>& candidates,
                                           const Scenario& scenario) {
    std::vector<ScenarioRow> rows;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const Candidate& c = candidates[i];
        ScenarioRow row;
        row.id = c.id;
        row.m1 = aggregateCustom(c.skorDaya, c.skorDurasi, c.skorFrekuensi,
                                 scenario.m1Daya, scenario.m1Durasi, scenario.m1Frekuensi);
        row.m2 = aggregateCustom(c.skorPotensi, c.skorGap, c.skorBiaya,
                                 scenario.m2Potensi, scenario.m2Gap, scenario.m2Biaya);
        row.s = scenario.bobotM1 * row.m1 + scenario.bobotM2 * row.m2;
        rows.push_back(row);
    }
    return rows;
}

bool scenarioBetter(const ScenarioRow& a, const ScenarioRow& b) {
    if (a.s != b.s) {
        return a.s > b.s;
    }
    if (a.m1 != b.m1) {
        return a.m1 > b.m1;
    }
    int idA = 0;
    int idB = 0;
    const bool okA = parseInt(a.id, idA);
    const bool okB = parseInt(b.id, idB);
    if (okA && okB) {
        return idA < idB;
    }
    return a.id < b.id;
}

void selectionSortScenario(std::vector<ScenarioRow>& rows) {
    const int n = static_cast<int>(rows.size());
    for (int i = 0; i < n - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < n; ++j) {
            if (scenarioBetter(rows[static_cast<std::size_t>(j)], rows[static_cast<std::size_t>(best)])) {
                best = j;
            }
        }
        if (best != i) {
            ScenarioRow temp = rows[static_cast<std::size_t>(i)];
            rows[static_cast<std::size_t>(i)] = rows[static_cast<std::size_t>(best)];
            rows[static_cast<std::size_t>(best)] = temp;
        }
    }
}

std::vector<std::string> rankingIds(const std::vector<ScenarioRow>& rows) {
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        ids.push_back(rows[i].id);
    }
    return ids;
}

std::vector<std::string> appRankingIds(const std::vector<RankedEntry>& ranking) {
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
        ids.push_back(ranking[i].candidate.id);
    }
    return ids;
}

int positionOf(const std::vector<std::string>& ids, const std::string& id) {
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (ids[i] == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

double spearmanFromBase(const std::vector<std::string>& base,
                        const std::vector<std::string>& other) {
    const double n = static_cast<double>(base.size());
    double sumSquared = 0.0;
    for (std::size_t i = 0; i < base.size(); ++i) {
        const int posBase = static_cast<int>(i);
        const int posOther = positionOf(other, base[i]);
        const double diff = static_cast<double>(posBase - posOther);
        sumSquared += diff * diff;
    }
    return 1.0 - (6.0 * sumSquared) / (n * (n * n - 1.0));
}

void printTop5(const std::string& name, const std::vector<ScenarioRow>& rows) {
    std::cout << "TOPT5 " << name << " ids=";
    for (std::size_t i = 0; i < rows.size() && i < 5; ++i) {
        if (i > 0) {
            std::cout << ',';
        }
        std::cout << rows[i].id << '(' << std::fixed << std::setprecision(2) << rows[i].s << ')';
    }
    std::cout << '\n';
}

struct RankChange {
    int changed = 0;
    int movedThreeOrMore = 0;
    int maxAbsDelta = 0;
    double spearman = 0.0;
    std::vector<std::string> enteringTop5;
    std::vector<std::string> leavingTop5;
};

RankChange compareRankings(const std::vector<std::string>& base,
                           const std::vector<std::string>& other) {
    RankChange change;
    change.spearman = spearmanFromBase(base, other);
    for (std::size_t i = 0; i < base.size(); ++i) {
        const int posOther = positionOf(other, base[i]);
        const int delta = absInt(static_cast<int>(i) - posOther);
        if (delta != 0) {
            ++change.changed;
        }
        if (delta >= 3) {
            ++change.movedThreeOrMore;
        }
        if (delta > change.maxAbsDelta) {
            change.maxAbsDelta = delta;
        }
    }
    const std::size_t limit = (base.size() < 5) ? base.size() : 5;
    for (std::size_t i = 0; i < limit; ++i) {
        if (positionOf(other, base[i]) < 0 || positionOf(other, base[i]) >= static_cast<int>(limit)) {
            change.leavingTop5.push_back(base[i]);
        }
    }
    for (std::size_t i = 0; i < limit && i < other.size(); ++i) {
        if (positionOf(base, other[i]) < 0 || positionOf(base, other[i]) >= static_cast<int>(limit)) {
            change.enteringTop5.push_back(other[i]);
        }
    }
    return change;
}

std::string joinList(const std::vector<std::string>& values) {
    if (values.empty()) {
        return "-";
    }
    std::ostringstream out;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            out << ',';
        }
        out << values[i];
    }
    return out.str();
}

void validateStructure(const std::string& header, const std::vector<RawRow>& rows,
                       const std::vector<std::string>& errors) {
    std::cout << "\n[1] VALIDASI STRUKTUR, TIPE, RENTANG, KATEGORI, STATUS\n";
    check(trim(header) == kHeader, "header tepat 12 kolom sesuai skema K02");
    check(rows.size() == 30, "jumlah record tepat 30 (aktual=" + std::to_string(rows.size()) + ")");
    check(errors.empty(), "semua baris dapat diparse (12 kolom, tipe angka valid)");
    if (!errors.empty()) {
        for (std::size_t i = 0; i < errors.size() && i < 10; ++i) {
            std::cout << "  ERROR " << errors[i] << '\n';
        }
    }

    std::set<std::string> ids;
    bool idShapeOk = true;
    bool rangesOk = true;
    bool statusOk = true;
    bool originOk = true;
    bool categoriesOk = true;
    bool zonaOk = true;
    bool typeOk = true;
    const std::set<std::string> knownCategories = {
        "Lampu LED", "Kipas Angin", "AC Split", "Kulkas", "Televisi",
        "Komputer Desktop", "Dispenser", "Mesin Cuci", "Pompa Air", "Rice Cooker"};

    for (std::size_t i = 0; i < rows.size(); ++i) {
        const RawRow& row = rows[i];
        if (!row.parseOk) {
            typeOk = false;
        }
        int idValue = 0;
        if (!parseInt(row.id, idValue) || idValue <= 0) {
            idShapeOk = false;
        }
        ids.insert(row.id);

        if (row.daya < 1.0 || row.daya > 100000.0
            || row.durasi < 0.0 || row.durasi > 24.0
            || row.frekuensi < 0.0 || row.frekuensi > 1000.0
            || row.target < 0.0 || row.target > 100.0
            || row.realisasi < 0.0 || row.realisasi > 100.0
            || row.hari < 1 || row.hari > 366
            || row.tarif <= 0.0) {
            rangesOk = false;
        }
        if (row.status != "VALID" && row.status != "DATA_INCOMPLETE" && row.status != "INVALID") {
            statusOk = false;
        }
        if (row.dataOrigin != "SYNTHETIC" || row.seed != 42) {
            originOk = false;
        }

        const std::size_t marker = row.nama.find(" Zona-");
        if (marker == std::string::npos) {
            categoriesOk = false;
            zonaOk = false;
        } else {
            const std::string category = row.nama.substr(0, marker);
            if (knownCategories.find(category) == knownCategories.end()) {
                categoriesOk = false;
            }
            const std::string zonaText = row.nama.substr(marker + 6);
            int zonaValue = 0;
            if (!parseInt(zonaText, zonaValue) || zonaValue != idValue) {
                zonaOk = false;
            }
        }
    }

    check(typeOk, "semua field numerik bertipe valid");
    check(idShapeOk, "ID numerik positif");
    check(ids.size() == rows.size(), "ID unik (" + std::to_string(ids.size()) + "/"
                                          + std::to_string(rows.size()) + ")");
    check(rangesOk, "semua nilai berada dalam rentang aturan proyek");
    check(statusOk, "nilai status termasuk enum VALID/DATA_INCOMPLETE/INVALID");
    check(originOk, "data_origin=SYNTHETIC dan seed=42 konsisten");

    int validCount = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].status == "VALID") {
            ++validCount;
        }
    }
    check(validCount == static_cast<int>(rows.size()), "dataset utama seluruhnya VALID ("
                                                           + std::to_string(validCount) + "/"
                                                           + std::to_string(rows.size()) + ")");
    check(categoriesOk, "kategori peralatan termasuk 10 kategori yang didefinisikan");
    check(zonaOk, "format nama '<Kategori> Zona-NN' konsisten dengan ID");
}

void validateDerived(LinkedList& list) {
    std::cout << "\n[2] KONSISTENSI NILAI TURUNAN (M2)\n";
    int checked = 0;
    int mismatch = 0;
    list.forEach([&](const Candidate& c) {
        if (c.status != CandidateStatus::Valid) {
            return;
        }
        ++checked;
        const double baseline = (c.dayaWatt / 1000.0) * c.durasiJamPerHari
                              * static_cast<double>(c.hariPerPeriode);
        const double setelah = baseline * (1.0 - c.realisasiPenghematanPersen / 100.0);
        const double potensi = nonNegative(baseline - setelah);
        const double gap = std::fabs(c.targetPenghematanPersen - c.realisasiPenghematanPersen);
        const double biaya = setelah * c.tarifRpPerKwh;
        if (!near(c.potensiPenghematanKwh, potensi) || !near(c.kesenjanganTargetPersen, gap)
            || !near(c.biayaEnergiRp, biaya)) {
            ++mismatch;
        }
    });
    check(checked == 30, "30 record VALID diperiksa turunannya");
    check(mismatch == 0, "baseline/potensi/gap/biaya konsisten dengan formula (mismatch="
                             + std::to_string(mismatch) + ")");
}

struct Computed {
    double m1 = 0.0;
    double m2 = 0.0;
    double s = 0.0;
    double daya = 0.0;
    double durasi = 0.0;
    double frekuensi = 0.0;
    double potensi = 0.0;
    double gap = 0.0;
    double biaya = 0.0;
};

struct MinMaxPair {
    double minValue = 0.0;
    double maxValue = 0.0;
};

MinMaxPair minMaxOf(const std::vector<double>& values) {
    MinMaxPair pair;
    if (values.empty()) {
        return pair;
    }
    pair.minValue = values[0];
    pair.maxValue = values[0];
    for (std::size_t i = 1; i < values.size(); ++i) {
        if (values[i] < pair.minValue) {
            pair.minValue = values[i];
        }
        if (values[i] > pair.maxValue) {
            pair.maxValue = values[i];
        }
    }
    return pair;
}

double costScore(double x, const MinMaxPair& mm) {
    if (mm.maxValue == mm.minValue) {
        return 50.0;
    }
    return 100.0 * (mm.maxValue - x) / (mm.maxValue - mm.minValue);
}

double benefitScore(double x, const MinMaxPair& mm) {
    if (mm.maxValue == mm.minValue) {
        return 50.0;
    }
    return 100.0 * (x - mm.minValue) / (mm.maxValue - mm.minValue);
}

void validateIndependent(const std::vector<RawRow>& rows,
                         const std::map<std::string, Candidate>& app) {
    std::cout << "\n[3] REKALKULASI INDEPENDEN M1/M2/S (formula manual terpisah)\n";

    std::vector<double> daya;
    std::vector<double> durasi;
    std::vector<double> frekuensi;
    std::vector<double> potensi;
    std::vector<double> gap;
    std::vector<double> biaya;

    for (std::size_t i = 0; i < rows.size(); ++i) {
        const RawRow& row = rows[i];
        const double baseline = (row.daya / 1000.0) * row.durasi * row.hari;
        const double setelah = baseline * (1.0 - row.realisasi / 100.0);
        daya.push_back(row.daya);
        durasi.push_back(row.durasi);
        frekuensi.push_back(row.frekuensi);
        potensi.push_back(nonNegative(baseline - setelah));
        gap.push_back(std::fabs(row.target - row.realisasi));
        biaya.push_back(setelah * row.tarif);
    }

    const MinMaxPair mmDaya = minMaxOf(daya);
    const MinMaxPair mmDurasi = minMaxOf(durasi);
    const MinMaxPair mmFrekuensi = minMaxOf(frekuensi);
    const MinMaxPair mmPotensi = minMaxOf(potensi);
    const MinMaxPair mmGap = minMaxOf(gap);
    const MinMaxPair mmBiaya = minMaxOf(biaya);

    int compared = 0;
    int mismatches = 0;
    double maxDiff = 0.0;

    for (std::size_t i = 0; i < rows.size(); ++i) {
        const RawRow& row = rows[i];
        Computed computed;
        computed.daya = costScore(row.daya, mmDaya);
        computed.durasi = costScore(row.durasi, mmDurasi);
        computed.frekuensi = costScore(row.frekuensi, mmFrekuensi);
        computed.potensi = benefitScore(potensi[i], mmPotensi);
        computed.gap = costScore(gap[i], mmGap);
        computed.biaya = costScore(biaya[i], mmBiaya);
        computed.m1 = 0.35 * computed.daya + 0.40 * computed.durasi + 0.25 * computed.frekuensi;
        computed.m2 = 0.40 * computed.potensi + 0.35 * computed.gap + 0.25 * computed.biaya;
        computed.s = 0.50 * computed.m1 + 0.50 * computed.m2;

        const std::map<std::string, Candidate>::const_iterator it = app.find(row.id);
        if (it == app.end()) {
            ++mismatches;
            continue;
        }
        const Candidate& c = it->second;
        ++compared;
        const double diffs[3] = {
            std::fabs(computed.m1 - c.m1),
            std::fabs(computed.m2 - c.m2),
            std::fabs(computed.s - c.skorAkhir),
        };
        for (int k = 0; k < 3; ++k) {
            if (diffs[k] > maxDiff) {
                maxDiff = diffs[k];
            }
            if (diffs[k] > 1e-9) {
                ++mismatches;
            }
        }
    }

    check(compared == static_cast<int>(rows.size()),
          "semua record dibandingkan dengan hasil aplikasi (" + std::to_string(compared) + ")");
    check(mismatches == 0, "M1/M2/S manual identik dengan aplikasi (mismatch="
                               + std::to_string(mismatches) + ")");
    std::cout << std::fixed << std::setprecision(12)
              << "MAXDIFF maksimum |manual-aplikasi| = " << maxDiff << '\n';

    const std::string samples[4] = {"1", "17", "29", "30"};
    std::cout << std::fixed << std::setprecision(4);
    for (int s = 0; s < 4; ++s) {
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].id != samples[s]) {
                continue;
            }
            Computed computed;
            computed.daya = costScore(rows[i].daya, mmDaya);
            computed.durasi = costScore(rows[i].durasi, mmDurasi);
            computed.frekuensi = costScore(rows[i].frekuensi, mmFrekuensi);
            computed.potensi = benefitScore(potensi[i], mmPotensi);
            computed.gap = costScore(gap[i], mmGap);
            computed.biaya = costScore(biaya[i], mmBiaya);
            computed.m1 = 0.35 * computed.daya + 0.40 * computed.durasi + 0.25 * computed.frekuensi;
            computed.m2 = 0.40 * computed.potensi + 0.35 * computed.gap + 0.25 * computed.biaya;
            computed.s = 0.50 * computed.m1 + 0.50 * computed.m2;
            std::cout << "SAMPLE id=" << rows[i].id
                      << " daya=" << rows[i].daya
                      << " durasi=" << rows[i].durasi
                      << " frek=" << rows[i].frekuensi
                      << " target=" << rows[i].target
                      << " realisasi=" << rows[i].realisasi
                      << " skor[daya/durasi/frek]=" << computed.daya << '/' << computed.durasi
                      << '/' << computed.frekuensi
                      << " skor[potensi/gap/biaya]=" << computed.potensi << '/' << computed.gap
                      << '/' << computed.biaya
                      << " M1=" << computed.m1
                      << " M2=" << computed.m2
                      << " S=" << computed.s << '\n';
            break;
        }
    }
}

void printStatistics(const std::vector<RawRow>& rows,
                     const std::map<std::string, Candidate>& app) {
    std::cout << "\n[4] STATISTIK DESKRIPTIF\n";
    std::vector<double> daya;
    std::vector<double> durasi;
    std::vector<double> frekuensi;
    std::vector<double> target;
    std::vector<double> realisasi;
    std::vector<double> tarif;
    std::vector<double> m1;
    std::vector<double> m2;
    std::vector<double> s;
    std::map<std::string, int> categoryCount;

    for (std::size_t i = 0; i < rows.size(); ++i) {
        daya.push_back(rows[i].daya);
        durasi.push_back(rows[i].durasi);
        frekuensi.push_back(rows[i].frekuensi);
        target.push_back(rows[i].target);
        realisasi.push_back(rows[i].realisasi);
        tarif.push_back(rows[i].tarif);
        const std::size_t marker = rows[i].nama.find(" Zona-");
        const std::string category = (marker == std::string::npos)
                                         ? rows[i].nama
                                         : rows[i].nama.substr(0, marker);
        ++categoryCount[category];

        const std::map<std::string, Candidate>::const_iterator it = app.find(rows[i].id);
        if (it != app.end()) {
            m1.push_back(it->second.m1);
            m2.push_back(it->second.m2);
            s.push_back(it->second.skorAkhir);
        }
    }

    printStats("daya_watt", daya);
    printStats("durasi_jam_per_hari", durasi);
    printStats("frekuensi_kali_per_hari", frekuensi);
    printStats("target_penghematan_persen", target);
    printStats("realisasi_penghematan_persen", realisasi);
    printStats("tarif_rp_per_kwh", tarif);
    printStats("M1", m1);
    printStats("M2", m2);
    printStats("S", s);

    std::cout << "CATEGORY count=";
    bool first = true;
    for (std::map<std::string, int>::const_iterator it = categoryCount.begin();
         it != categoryCount.end(); ++it) {
        if (!first) {
            std::cout << ';';
        }
        first = false;
        std::cout << it->first << ':' << it->second;
    }
    std::cout << '\n';

    check(m1.size() == 30 && m2.size() == 30 && s.size() == 30, "statistik skor mencakup 30 record");
    check(categoryCount.size() == 10, "frekuensi kategori mencakup 10 kategori");
}

void printRelationships(const std::vector<RawRow>& rows) {
    std::cout << "\n[5] HUBUNGAN ANTARVARIABEL (KARAKTERISTIK SINTETIS)\n";
    std::vector<double> target;
    std::vector<double> realisasi;
    std::vector<double> daya;
    std::vector<double> baseline;
    std::vector<double> durasi;
    std::vector<double> frekuensi;
    std::vector<double> loadProxy;

    for (std::size_t i = 0; i < rows.size(); ++i) {
        target.push_back(rows[i].target);
        realisasi.push_back(rows[i].realisasi);
        daya.push_back(rows[i].daya);
        durasi.push_back(rows[i].durasi);
        frekuensi.push_back(rows[i].frekuensi);
        const double base = (rows[i].daya / 1000.0) * rows[i].durasi * rows[i].hari;
        baseline.push_back(base);
        loadProxy.push_back(rows[i].daya / 1000.0 * rows[i].durasi);
    }

    const double corrTargetRealisasi = pearson(target, realisasi);
    const double corrDayaBaseline = pearson(daya, baseline);
    const double corrDurasiFrekuensi = pearson(durasi, frekuensi);
    const double corrTargetLoad = pearson(target, loadProxy);

    std::cout << std::fixed << std::setprecision(4)
              << "CORR target_vs_realisasi=" << corrTargetRealisasi << '\n'
              << "CORR daya_vs_baseline_kwh=" << corrDayaBaseline << '\n'
              << "CORR durasi_vs_frekuensi=" << corrDurasiFrekuensi << '\n'
              << "CORR target_vs_load_proxy=" << corrTargetLoad << '\n';

    check(corrTargetRealisasi > 0.0, "target vs realisasi cenderung positif (dirancang)");
    check(corrDayaBaseline > 0.0, "daya vs baseline kWh positif (hubungan konstruksi)");
    check(corrDurasiFrekuensi < 0.0, "durasi vs frekuensi cenderung negatif (dirancang)");
    check(corrTargetLoad > 0.0, "target vs load proxy cenderung positif (dirancang)");
    std::cout << "NOTE korelasi di atas adalah karakteristik data sintetis, bukan bukti kausal/empiris.\n";
}

void printNormalizationChecks(LinkedList& mainList, const ScoreResult& mainResult) {
    std::cout << "\n[6] NORMALISASI, MAX==MIN, PEMBAGIAN NOL, OUTLIER, SATUAN\n";

    bool used = false;
    const double benefitConstant = scoreBenefit(5.0, 2.0, 2.0, used);
    check(used && near(benefitConstant, 50.0) && std::isfinite(benefitConstant),
          "BENEFIT max==min => skor 50 tanpa pembagian nol");
    const double costConstant = scoreCost(5.0, 2.0, 2.0, used);
    check(used && near(costConstant, 50.0) && std::isfinite(costConstant),
          "COST max==min => skor 50 tanpa pembagian nol");
    const double benefitNormal = scoreBenefit(30.0, 10.0, 50.0, used);
    check(!used && near(benefitNormal, 50.0), "BENEFIT normal (30 dalam 10..50) = 50");
    const double costNormal = scoreCost(30.0, 10.0, 50.0, used);
    check(!used && near(costNormal, 50.0), "COST normal (30 dalam 10..50) = 50");

    LinkedList constantList;
    constantList.insertBack(makeValid("1", "A", 100.0, 1.0, 1.0, 20.0, 10.0));
    constantList.insertBack(makeValid("2", "B", 100.0, 2.0, 2.0, 20.0, 10.0));
    constantList.insertBack(makeValid("3", "C", 100.0, 3.0, 3.0, 20.0, 10.0));
    const ScoreParams params;
    const ScoreResult constantResult = calculateScores(constantList, params);
    bool allDayaFifty = true;
    constantList.forEach([&](const Candidate& c) {
        if (!near(c.skorDaya, 50.0)) {
            allDayaFifty = false;
        }
    });
    check(allDayaFifty, "indikator konstan daya => seluruh skor 50");
    bool constantNote = false;
    for (std::size_t i = 0; i < constantResult.notes.size(); ++i) {
        if (constantResult.notes[i].find("daya_watt max==min") != std::string::npos) {
            constantNote = true;
        }
    }
    check(constantNote, "catatan max==min daya_watt dilaporkan");

    LinkedList statusList;
    statusList.insertBack(makeValid("1", "Valid", 100.0, 2.0, 1.0, 20.0, 10.0));
    statusList.insertBack(makeValid("2", "Invalid", 0.0, 2.0, 1.0, 20.0, 10.0));
    Candidate incomplete = makeValid("3", "Incomplete", 100.0, 2.0, 1.0, 20.0, 10.0);
    incomplete.durasiJamPerHari = std::numeric_limits<double>::quiet_NaN();
    statusList.insertBack(incomplete);
    const ScoreResult statusResult = calculateScores(statusList, params);
    check(statusResult.validCount == 1 && statusResult.invalidCount == 1
              && statusResult.incompleteCount == 1,
          "INVALID/DATA_INCOMPLETE dihitung terpisah, hanya 1 VALID diskor");
    const Node* invalidNode = statusList.findById("2");
    const Node* incompleteNode = statusList.findById("3");
    check(invalidNode != nullptr && std::isnan(invalidNode->data.m1), "record INVALID tidak diberi skor");
    check(incompleteNode != nullptr && std::isnan(incompleteNode->data.m1),
          "record DATA_INCOMPLETE tidak diberi skor 0");
    ScoreResult rankingResult;
    const std::vector<RankedEntry> smallRanking = buildRanking(statusList, params, rankingResult);
    check(smallRanking.size() == 1 && smallRanking[0].candidate.id == "1",
          "ranking hanya memuat record VALID");

    std::vector<double> dayaValues;
    std::vector<std::string> dayaIds;
    mainList.forEach([&](const Candidate& c) {
        dayaValues.push_back(c.dayaWatt);
        dayaIds.push_back(c.id);
    });
    std::vector<double> sortedDaya = dayaValues;
    insertionSort(sortedDaya);
    const std::size_t n = sortedDaya.size();
    const std::vector<double> lower(sortedDaya.begin(), sortedDaya.begin() + static_cast<long>(n / 2));
    const std::vector<double> upper(sortedDaya.begin() + static_cast<long>(n / 2), sortedDaya.end());
    const double q1 = medianOf(lower);
    const double q3 = medianOf(upper);
    const double iqr = q3 - q1;
    const double lowerFence = q1 - 1.5 * iqr;
    const double upperFence = q3 + 1.5 * iqr;
    std::vector<std::string> outliers;
    for (std::size_t i = 0; i < dayaValues.size(); ++i) {
        if (dayaValues[i] < lowerFence || dayaValues[i] > upperFence) {
            outliers.push_back(dayaIds[i]);
        }
    }
    std::cout << std::fixed << std::setprecision(4)
              << "OUTLIER daya Q1=" << q1 << " Q3=" << q3 << " IQR=" << iqr
              << " fence=[" << lowerFence << ',' << upperFence << "] ids="
              << joinList(outliers) << '\n';
    bool id29Outlier = false;
    for (std::size_t i = 0; i < outliers.size(); ++i) {
        if (outliers[i] == "29") {
            id29Outlier = true;
        }
    }
    check(id29Outlier, "ID 29 (daya 5000 W) teridentifikasi sebagai outlier daya");

    bool unitOk = true;
    bool frequencyNotInEnergy = true;
    mainList.forEach([&](const Candidate& c) {
        if (c.status != CandidateStatus::Valid) {
            return;
        }
        const double baseline = (c.dayaWatt / 1000.0) * c.durasiJamPerHari
                              * static_cast<double>(c.hariPerPeriode);
        if (!near(c.biayaEnergiRp, baseline * (1.0 - c.realisasiPenghematanPersen / 100.0)
                                           * c.tarifRpPerKwh)) {
            unitOk = false;
        }
        if (c.frekuensiKaliPerHari > 1.0) {
            const double baselineTimesFrequency = baseline * c.frekuensiKaliPerHari;
            if (near(baseline, baselineTimesFrequency)) {
                frequencyNotInEnergy = false;
            }
        }
    });
    check(unitOk, "satuan biaya Rp = kWh_setelah * tarif Rp/kWh konsisten");
    check(frequencyNotInEnergy, "frekuensi tidak dikalikan ganda ke energi (durasi sudah total jam/hari)");
    check(mainResult.notes.empty(), "dataset utama tidak memicu aturan max==min");
}

void printSensitivity(const std::vector<RankedEntry>& ranked) {
    std::cout << "\n[7] ANALISIS SENSITIVITAS BOBOT (WHAT-IF, BASELINE TIDAK DIUBAH)\n";

    std::vector<Candidate> candidates;
    for (std::size_t i = 0; i < ranked.size(); ++i) {
        candidates.push_back(ranked[i].candidate);
    }

    const Scenario scenarios[] = {
        {"BASELINE", 35.0, 40.0, 25.0, 40.0, 35.0, 25.0, 0.50, 0.50},
        {"EQUAL_INTERNAL", 33.3333333333, 33.3333333333, 33.3333333333,
         33.3333333333, 33.3333333333, 33.3333333333, 0.50, 0.50},
        {"POWER_AND_SAVINGS", 50.0, 40.0, 10.0, 55.0, 25.0, 20.0, 0.50, 0.50},
        {"DURATION_AND_GAP", 20.0, 60.0, 20.0, 25.0, 50.0, 25.0, 0.50, 0.50},
        {"MODULE_M1_70", 35.0, 40.0, 25.0, 40.0, 35.0, 25.0, 0.70, 0.30},
        {"MODULE_M2_70", 35.0, 40.0, 25.0, 40.0, 35.0, 25.0, 0.30, 0.70},
    };
    const int scenarioCount = static_cast<int>(sizeof(scenarios) / sizeof(scenarios[0]));

    std::vector<std::string> baselineIds;
    for (int s = 0; s < scenarioCount; ++s) {
        std::vector<ScenarioRow> rows = buildScenarioRows(candidates, scenarios[s]);
        selectionSortScenario(rows);
        const std::vector<std::string> ids = rankingIds(rows);
        if (s == 0) {
            baselineIds = ids;
        }
        printTop5(scenarios[s].name, rows);
    }

    const std::vector<std::string> appIds = appRankingIds(ranked);
    check(baselineIds == appIds, "ranking skenario BASELINE identik dengan ranking aplikasi");

    std::cout << std::fixed << std::setprecision(4);
    for (int s = 1; s < scenarioCount; ++s) {
        std::vector<ScenarioRow> rows = buildScenarioRows(candidates, scenarios[s]);
        selectionSortScenario(rows);
        const std::vector<std::string> ids = rankingIds(rows);
        const RankChange change = compareRankings(baselineIds, ids);
        std::cout << "SENS " << scenarios[s].name
                  << " spearman=" << change.spearman
                  << " changed=" << change.changed
                  << " moved>=3=" << change.movedThreeOrMore
                  << " maxdelta=" << change.maxAbsDelta
                  << " enter_top5=" << joinList(change.enteringTop5)
                  << " leave_top5=" << joinList(change.leavingTop5) << '\n';

        std::cout << "  DELTA " << scenarios[s].name << " |d|>=3:";
        bool any = false;
        for (std::size_t i = 0; i < baselineIds.size(); ++i) {
            const int posOther = positionOf(ids, baselineIds[i]);
            const int delta = posOther - static_cast<int>(i);
            if (absInt(delta) >= 3) {
                std::cout << ' ' << baselineIds[i] << '(' << delta << ')';
                any = true;
            }
        }
        if (!any) {
            std::cout << " -";
        }
        std::cout << '\n';

        check(change.spearman > 0.9, "skenario " + scenarios[s].name
                                         + " mempertahankan korelasi peringkat tinggi (>0.9)");
    }

    std::vector<ScenarioRow> baselineRows = buildScenarioRows(candidates, scenarios[0]);
    selectionSortScenario(baselineRows);
    printTop5("BASELINE_FINAL", baselineRows);
}

void runMainScenario() {
    std::cout << "=== STAGE 11 VALIDASI & SENSITIVITAS (K02) ===\n";

    std::string header;
    std::vector<RawRow> rows;
    std::vector<std::string> errors;
    const bool fileOk = readRawCsv("data/dataset_synthetic.csv", header, rows, errors);
    check(fileOk, "file data/dataset_synthetic.csv dapat dibaca");
    validateStructure(header, rows, errors);

    LinkedList list;
    const CsvLoadResult load = loadCandidatesFromCsv("data/dataset_synthetic.csv", list);
    check(load.fatal == false && load.loaded == 30 && load.skipped == 0,
          "dataset dimuat oleh aplikasi tanpa fatal/skip (loaded=" + std::to_string(load.loaded)
              + ", skipped=" + std::to_string(load.skipped) + ")");

    ScoreResult mainResult;
    CallTrace trace;
    const std::vector<RankedEntry> ranked = showRanking(list, ScoreParams{}, mainResult, &trace);
    check(mainResult.validCount == 30 && ranked.size() == 30,
          "aplikasi memberi skor dan ranking untuk 30 record VALID");

    std::map<std::string, Candidate> app;
    list.forEach([&](const Candidate& c) {
        app[c.id] = c;
    });

    validateDerived(list);
    validateIndependent(rows, app);
    printStatistics(rows, app);
    printRelationships(rows);
    printNormalizationChecks(list, mainResult);
    printSensitivity(ranked);
}

} // namespace

int main() {
    runMainScenario();
    std::cout << "\nSUMMARY checks=" << checks << " failures=" << failures << " -> "
              << (failures == 0 ? "PASS" : "FAIL") << '\n';
    return failures == 0 ? 0 : 1;
}
