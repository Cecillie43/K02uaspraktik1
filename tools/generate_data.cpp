#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int kRecordCount = 30;
constexpr int kDaysPerPeriod = 30;
constexpr double kTariffRpPerKwh = 1500.0;
constexpr int kCsvFieldCount = 12;

struct Category {
    const char* name;
    double powerMin;
    double powerMax;
    double durationBase;
    double frequencyBase;
};

const std::vector<Category> kCategories = {
    {"Lampu LED", 5.0, 20.0, 6.0, 2.0},
    {"Kipas Angin", 30.0, 70.0, 6.0, 2.0},
    {"AC Split", 320.0, 1200.0, 6.0, 2.0},
    {"Kulkas", 80.0, 220.0, 21.0, 1.0},
    {"Televisi", 45.0, 160.0, 4.5, 1.5},
    {"Komputer Desktop", 140.0, 480.0, 7.0, 1.0},
    {"Dispenser", 230.0, 520.0, 5.0, 3.0},
    {"Mesin Cuci", 280.0, 650.0, 1.8, 1.2},
    {"Pompa Air", 220.0, 780.0, 1.5, 2.0},
    {"Rice Cooker", 300.0, 720.0, 1.6, 1.4},
};

const std::vector<int> kCategoryWeights = {3, 2, 2, 2, 2, 2, 1, 1, 1, 1};

struct Record {
    int id;
    std::string category;
    double power;
    double duration;
    double frequency;
    double target;
    double realization;
};

double clampValue(double value, double lo, double hi) {
    if (value < lo) {
        return lo;
    }
    if (value > hi) {
        return hi;
    }
    return value;
}

double roundTo(double value, int decimals) {
    const double factor = std::pow(10.0, decimals);
    return std::round(value * factor) / factor;
}

std::string buildName(const Record& record) {
    std::ostringstream oss;
    oss << record.category << " Zona-" << std::setw(2) << std::setfill('0') << record.id;
    return oss.str();
}

std::vector<Record> generateRecords(unsigned int seed) {
    std::mt19937 rng(seed);
    std::discrete_distribution<int> categoryDist(kCategoryWeights.begin(), kCategoryWeights.end());
    std::discrete_distribution<int> intensityDist({30, 45, 25});
    std::uniform_real_distribution<double> unit(0.0, 1.0);

    std::vector<Record> records;
    records.reserve(kRecordCount);

    for (int i = 1; i <= kRecordCount; ++i) {
        const Category& category = kCategories[categoryDist(rng)];
        const int intensityIndex = intensityDist(rng);
        double intensityFactor = 1.0;
        if (intensityIndex == 0) {
            intensityFactor = 0.60;
        } else if (intensityIndex == 2) {
            intensityFactor = 1.35;
        }

        const double efficiency = 0.80 + 0.32 * unit(rng);
        const double powerNoise = 0.85 + 0.30 * unit(rng);
        double power = (category.powerMin + (category.powerMax - category.powerMin) * unit(rng))
                       * efficiency * powerNoise;
        power = clampValue(roundTo(power, 1), 1.0, 100000.0);

        double duration = category.durationBase * intensityFactor * (0.85 + 0.30 * unit(rng));
        duration = clampValue(roundTo(duration, 2), 0.50, 24.0);

        double frequency = category.frequencyBase * (0.75 + 0.50 * unit(rng))
                           * (1.25 - 0.25 * intensityFactor);
        frequency = clampValue(std::round(frequency), 1.0, 24.0);

        const double loadProxy = (power / 1000.0) * duration;
        double target = 8.0 + 20.0 * intensityFactor + 4.0 * clampValue(loadProxy / 5.0, 0.0, 1.0)
                        + (-4.0 + 9.0 * unit(rng));
        target = clampValue(roundTo(target, 1), 5.0, 45.0);

        const double discipline = 0.55 + 0.53 * unit(rng);
        double realization = target * discipline + (-6.0 + 12.0 * unit(rng));
        realization = clampValue(roundTo(realization, 1), 0.0, 100.0);

        records.push_back({i, category.name, power, duration, frequency, target, realization});
    }

    records[23] = records[22];
    records[23].id = 24;

    records[25].category = "Kulkas";
    records[25].power = 180.0;
    records[25].duration = 24.0;
    records[25].frequency = 2.0;

    records[26].realization = 0.0;

    records[27].realization = 95.0;

    records[28].category = "AC Split";
    records[28].power = 5000.0;
    records[28].duration = 10.0;
    records[28].frequency = 6.0;
    records[28].target = 40.0;
    records[28].realization = 15.0;

    records[29].category = "Lampu LED";
    records[29].power = 5.0;
    records[29].duration = 1.0;
    records[29].frequency = 2.0;
    records[29].target = 5.0;
    records[29].realization = 5.0;

    return records;
}

bool validateRecords(const std::vector<Record>& records, std::string& message) {
    if (static_cast<int>(records.size()) != kRecordCount) {
        message = "jumlah record tidak sama dengan 30";
        return false;
    }

    for (std::size_t i = 0; i < records.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (records[i].id == records[j].id) {
                message = "id duplikat";
                return false;
            }
        }

        const Record& record = records[i];
        if (record.id <= 0) {
            message = "id tidak valid";
            return false;
        }
        if (record.category.empty()) {
            message = "kategori kosong";
            return false;
        }
        if (!(record.power >= 1.0 && record.power <= 100000.0)) {
            message = "daya di luar rentang";
            return false;
        }
        if (!(record.duration >= 0.0 && record.duration <= 24.0)) {
            message = "durasi di luar rentang";
            return false;
        }
        if (!(record.frequency >= 0.0 && record.frequency <= 1000.0)) {
            message = "frekuensi di luar rentang";
            return false;
        }
        if (!(record.target >= 0.0 && record.target <= 100.0)) {
            message = "target di luar rentang";
            return false;
        }
        if (!(record.realization >= 0.0 && record.realization <= 100.0)) {
            message = "realisasi di luar rentang";
            return false;
        }
    }

    return true;
}

int countFields(const std::string& line) {
    int fields = 1;
    for (char ch : line) {
        if (ch == ',') {
            ++fields;
        }
    }
    return fields;
}

bool writeCsv(const std::vector<Record>& records,
              unsigned int seed,
              const std::string& path,
              std::string& message) {
    std::ofstream out(path);
    if (!out) {
        message = "tidak dapat membuka file output";
        return false;
    }

    out << "id,nama_peralatan,daya_watt,durasi_jam_per_hari,frekuensi_kali_per_hari,"
           "target_penghematan_persen,realisasi_penghematan_persen,hari_per_periode,"
           "tarif_rp_per_kwh,status,data_origin,seed\n";

    for (const Record& record : records) {
        out << record.id << ','
            << buildName(record) << ','
            << std::fixed << std::setprecision(1) << record.power << ','
            << std::setprecision(2) << record.duration << ','
            << static_cast<int>(std::llround(record.frequency)) << ','
            << std::setprecision(1) << record.target << ','
            << std::setprecision(1) << record.realization << ','
            << kDaysPerPeriod << ','
            << std::setprecision(2) << kTariffRpPerKwh << ','
            << "VALID,SYNTHETIC," << seed << '\n';
    }

    out.close();
    if (!out) {
        message = "gagal menulis file output";
        return false;
    }
    return true;
}

bool verifyCsv(const std::string& path, int expectedRecords, std::string& message) {
    std::ifstream in(path);
    if (!in) {
        message = "tidak dapat membaca ulang file output";
        return false;
    }

    std::string line;
    if (!std::getline(in, line)) {
        message = "header CSV tidak ditemukan";
        return false;
    }
    if (countFields(line) != kCsvFieldCount) {
        message = "jumlah kolom header tidak sesuai";
        return false;
    }

    int dataRows = 0;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        if (countFields(line) != kCsvFieldCount) {
            message = "jumlah kolom baris data tidak sesuai";
            return false;
        }
        ++dataRows;
    }

    if (dataRows != expectedRecords) {
        message = "jumlah baris data tidak sama dengan 30";
        return false;
    }
    return true;
}

void printSummary(const std::vector<Record>& records, unsigned int seed, const std::string& path) {
    double minPower = records.front().power;
    double maxPower = records.front().power;
    double minDuration = records.front().duration;
    double maxDuration = records.front().duration;
    double minTarget = records.front().target;
    double maxTarget = records.front().target;
    double minRealization = records.front().realization;
    double maxRealization = records.front().realization;

    for (const Record& record : records) {
        minPower = std::min(minPower, record.power);
        maxPower = std::max(maxPower, record.power);
        minDuration = std::min(minDuration, record.duration);
        maxDuration = std::max(maxDuration, record.duration);
        minTarget = std::min(minTarget, record.target);
        maxTarget = std::max(maxTarget, record.target);
        minRealization = std::min(minRealization, record.realization);
        maxRealization = std::max(maxRealization, record.realization);
    }

    std::cout << "Generated " << records.size() << " synthetic records\n";
    std::cout << "File: " << path << '\n';
    std::cout << "seed=" << seed << " data_origin=SYNTHETIC status=VALID header_fields="
              << kCsvFieldCount << '\n';
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "ranges: power[" << minPower << ',' << maxPower << "]W duration["
              << minDuration << ',' << maxDuration << "]h target[" << minTarget << ','
              << maxTarget << "]% realization[" << minRealization << ',' << maxRealization
              << "]%\n";
    std::cout << "VALIDATION: PASS\n";
}

}

int main(int argc, char** argv) {
    unsigned int seed = 42;
    if (argc > 1) {
        try {
            seed = static_cast<unsigned int>(std::stoul(argv[1]));
        } catch (const std::exception&) {
            std::cerr << "FAIL: argumen seed tidak valid\n";
            return 2;
        }
    }

    const std::string outputPath = "data/dataset_synthetic.csv";
    std::error_code ec;
    std::filesystem::create_directories("data", ec);
    if (ec) {
        std::cerr << "FAIL: tidak dapat membuat folder data: " << ec.message() << '\n';
        return 1;
    }

    const std::vector<Record> records = generateRecords(seed);

    std::string message;
    if (!validateRecords(records, message)) {
        std::cerr << "FAIL: " << message << '\n';
        return 1;
    }
    if (!writeCsv(records, seed, outputPath, message)) {
        std::cerr << "FAIL: " << message << '\n';
        return 1;
    }
    if (!verifyCsv(outputPath, kRecordCount, message)) {
        std::cerr << "FAIL: " << message << '\n';
        return 1;
    }

    printSummary(records, seed, outputPath);
    return 0;
}
