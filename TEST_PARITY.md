# TEST_PARITY — C++17 vs Demo Web (K02)

Tanggal: 2026-12-14
Dataset: `data/dataset_synthetic.csv` (30 record sintetis, seed 42)
Implementasi C++17: `src/` (utama)
Demo web: `web/index.html`, `web/style.css`, `web/app.js` (HTML/CSS/JS statis)

> Demo web bukan eksekusi binary C++ dan bukan backend. Paritas diuji pada formula/status
> yang sama dengan dataset yang sama. Hasil di bawah adalah bukti aktual, bukan klaim.

## Perintah uji

```bash
# C++17
g++ -std=c++17 -Wall -Wextra -pedantic -Isrc \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp \
  tests/stage12_parity.cpp -o stage12_parity
./stage12_parity > data/stage12_parity_cpp.log

# Web logic via Node (fungsi murni di web/app.js diekspor untuk uji)
node tools/parity_check.mjs > data/stage12_parity_web.log

# Bandingkan
diff data/stage12_parity_cpp.log data/stage12_parity_web.log
```

Hasil aktual: `diff` exit 0 (identik), `stage12_parity` exit 0, Node exit 0.

## Test vector (hasil aktual)

Vektor skor memakai dataset utama; nilai ditampilkan 6 desimal (presisi internal dihitung `double`).

| # | Vektor | C++17 M1 / M2 / S | Web M1 / M2 / S | Status |
|---:|---|---|---|---|
| 1 | ID 1 | 84.464142 / 57.735735 / 71.099939 | 84.464142 / 57.735735 / 71.099939 | PASS |
| 2 | ID 17 | 58.670070 / 67.220177 / 62.945124 | 58.670070 / 67.220177 / 62.945124 | PASS |
| 3 | ID 23 | 82.266127 / 64.139112 / 73.202619 | 82.266127 / 64.139112 / 73.202619 | PASS |
| 4 | ID 29 | 24.347826 / 63.724227 / 44.036026 | 24.347826 / 63.724227 / 44.036026 | PASS |
| 5 | ID 30 | 95.000000 / 60.001333 / 77.500667 | 95.000000 / 60.001333 / 77.500667 | PASS |

Vektor status/validasi:

| # | Kasus | C++17 | Web | Status |
|---:|---|---|---|---|
| 6 | Durasi kosong/NaN (`DATA_INCOMPLETE`) | `DATA_INCOMPLETE` | `DATA_INCOMPLETE` | PASS |
| 7 | Daya 0 di luar rentang (`INVALID`) | `INVALID` | `INVALID` | PASS |

Total: **7/7 vektor PASS**, output C++ dan web identik.

## Catatan batasan

- Paritas diuji pada fungsi murni (validasi, normalisasi, M1/M2/S) dengan dataset yang sama;
  tidak menguji rendering DOM/browser atau interaksi visual.
- Skor valid hanya untuk dataset/seed/skenario ini; normalisasi min–maks tidak boleh
  dibandingkan lintas dataset tanpa perhitungan ulang.
- Data sintetis; bukan bukti empiris, kausalitas, diagnosis, atau rekomendasi teknis.
- URL web publik: lihat `WEB_DEMO_URL.txt` (belum dipublikasikan tanpa persetujuan eksplisit).
