# VALIDASI DATA, STATISTIK, DAN ANALISIS SENSITIVITAS — K02

Kelompok: **K02 — Pemantauan dan Optimalisasi Konsumsi Energi**
Dataset: `data/dataset_synthetic.csv` (30 record sintetis, seed `42`)
Program validasi: `tests/stage11_test.cpp` (C++17)
Log bukti: `data/stage11_validation.log`, `data/stage11_validation_asan.log`

> Seluruh data bersifat sintetis. Formula, bobot, dan rubrik adalah rancangan simulasi UAS.
> Hasil di bawah **bukan** validitas empiris, bukti kausal, diagnosis, rekomendasi klinis/agronomi,
> jaminan keamanan, atau standar profesional.

---

## 1. Tujuan dan batasan

Tahap 11 memeriksa:

1. struktur, tipe, rentang, kategori, status, dan konsistensi turunan dataset;
2. statistik deskriptif serta ringkasan skor M1/M2/final (`S = 0.50·M1 + 0.50·M2`);
3. hubungan antarvariabel yang sengaja dibangun generator (ditandai sebagai karakteristik sintetis);
4. normalisasi, kasus `max==min`, pembagian nol, outlier, dan ketidaksesuaian satuan;
5. sensitivitas bobot sebagai skenario **WHAT-IF** terpisah tanpa mengubah bobot baseline;
6. rekomendasi dan keterbatasan.

Bobot baseline dari data dictionary **tidak diubah**: M1 = daya 35% / durasi 40% / frekuensi 25%,
M2 = potensi 40% / gap target 35% / biaya 25%, dan bobot modul 50/50.

---

## 2. Perintah yang dijalankan

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Isrc \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp \
  src/algorithms.cpp tests/stage11_test.cpp -o stage11_test
./stage11_test > data/stage11_validation.log 2>&1

g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address,undefined -Isrc \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp \
  src/algorithms.cpp tests/stage11_test.cpp -o stage11_test_asan
./stage11_test_asan > data/stage11_validation_asan.log 2>&1
```

Hasil aktual:

| Perintah | Hasil |
|---|---|
| Build normal | **PASS**, exit 0, tanpa warning |
| Run normal | **PASS**, `SUMMARY checks=45 failures=0 -> PASS`, exit 0 |
| Build + run ASan/UBSan | **PASS**, `SUMMARY checks=45 failures=0 -> PASS`, tanpa laporan leak/UB |

---

## 3. Validasi struktur, tipe, rentang, kategori, status

Validator membaca CSV mentah secara terpisah dari loader aplikasi, lalu memeriksa 12 field.

| Pemeriksaan | Hasil |
|---|---|
| File dapat dibaca | PASS |
| Header tepat 12 kolom sesuai skema K02 | PASS |
| Jumlah record tepat 30 | PASS |
| Semua baris 12 kolom dan tipe numerik valid | PASS |
| ID numerik positif dan unik (30/30) | PASS |
| Semua nilai dalam rentang aturan proyek | PASS |
| Status termasuk enum `VALID`/`DATA_INCOMPLETE`/`INVALID` | PASS |
| `data_origin=SYNTHETIC`, `seed=42` konsisten | PASS |
| Dataset utama seluruhnya `VALID` (30/30) | PASS |
| 10 kategori peralatan dikenali | PASS |
| Format nama `<Kategori> Zona-NN` konsisten dengan ID | PASS |
| Loader aplikasi memuat 30 record, `skipped=0`, tidak fatal | PASS |
| Aplikasi memberi skor/ranking untuk 30 record `VALID` | PASS |

Frekuensi kategori aktual:
`AC Split:5; Dispenser:1; Kipas Angin:2; Komputer Desktop:5; Kulkas:6; Lampu LED:3; Mesin Cuci:3; Pompa Air:1; Rice Cooker:2; Televisi:2`.

---

## 4. Konsistensi nilai turunan M2

Untuk setiap record `VALID`, nilai turunan hasil aplikasi dibandingkan dengan formula data dictionary:

- `baseline_kwh = daya_watt/1000 × durasi_jam_per_hari × hari_per_periode`
- `energi_setelah_kwh = baseline_kwh × (1 − realisasi_penghematan_persen/100)`
- `potensi_penghematan_kwh = max(0, baseline_kwh − energi_setelah_kwh)`
- `kesenjangan_target = |target_penghematan_persen − realisasi_penghematan_persen|`
- `biaya_energi_rp = energi_setelah_kwh × tarif_rp_per_kwh`

Hasil: **30/30 record diperiksa, mismatch = 0 (PASS)**.

---

## 5. Validasi independen perhitungan M1, M2, dan S

Rekalkulasi manual dilakukan di `tests/stage11_test.cpp` memakai formula terpisah dari
`src/scoring.cpp`: min–maks dihitung ulang dari 30 record `VALID`, konversi COST/BENEFIT
diterapkan per indikator, lalu agregasi M1/M2 dan `S = 0.50·M1 + 0.50·M2`.
Hasil manual dibandingkan dengan hasil aplikasi per ID.

Hasil: **30/30 record cocok, mismatch = 0, selisih maksimum = 0.000000000000 (PASS)**.

Contoh perhitungan (nilai indikator 0–100; M1/M2/S presisi internal, ditampilkan 4 desimal):

| ID | Daya (W) | Durasi | Frek | Target | Realisasi | Skor daya/durasi/frek | Skor potensi/gap/biaya | M1 | M2 | S |
|---:|---:|---:|---:|---:|---:|---|---|---:|---:|---:|
| 1 | 388.0 | 2.64 | 3 | 19.8 | 14.2 | 92.3323 / 92.8696 / 60.0000 | 1.9394 / 92.7835 / 97.9430 | 84.4641 | 57.7357 | 71.0999 |
| 17 | 194.8 | 24.00 | 1 | 41.0 | 39.1 | 96.2002 / 0.0000 / 100.0000 | 24.3734 / 97.5515 / 93.3111 | 58.6701 | 67.2202 | 62.9451 |
| 29 | 5000.0 | 10.00 | 6 | 40.0 | 15.0 | 0.0000 / 60.8696 / 0.0000 | 100.0000 / 67.7835 / 0.0000 | 24.3478 | 63.7242 | 44.0360 |
| 30 | 5.0 | 1.00 | 2 | 5.0 | 5.0 | 100.0000 / 100.0000 / 80.0000 | 0.0033 / 100.0000 / 100.0000 | 95.0000 | 60.0013 | 77.5007 |

Contoh verifikasi ID 1:
`M1 = 0.35(92.3323) + 0.40(92.8696) + 0.25(60.0000) = 84.4641`;
`M2 = 0.40(1.9394) + 0.35(92.7835) + 0.25(97.9430) = 57.7357`;
`S = 0.50(84.4641) + 0.50(57.7357) = 71.0999`.

Catatan hasil: ID 30 (peralatan kecil) unggul M1 karena daya/durasi minimum, sedangkan ID 29
(high-load ekstrem) memiliki skor daya/frekuensi 0 dan biaya 0 (COST) sehingga M1 rendah.

---

## 6. Statistik deskriptif

| Variabel | Min | Max | Mean | Median |
|---|---:|---:|---:|---:|
| `daya_watt` | 5.0000 | 5000.0000 | 422.1233 | 236.3000 |
| `durasi_jam_per_hari` | 1.0000 | 24.0000 | 7.5623 | 6.1600 |
| `frekuensi_kali_per_hari` | 1.0000 | 6.0000 | 1.6333 | 1.0000 |
| `target_penghematan_persen` | 5.0000 | 41.0000 | 28.2100 | 27.8500 |
| `realisasi_penghematan_persen` | 0.0000 | 95.0000 | 24.4833 | 22.1500 |
| `tarif_rp_per_kwh` | 1500.0000 | 1500.0000 | 1500.0000 | 1500.0000 |
| Skor **M1** | 24.3478 | 95.8284 | 82.4978 | 86.7515 |
| Skor **M2** | 29.6347 | 67.2202 | 57.4200 | 58.5699 |
| Skor **S** | 44.0360 | 77.5007 | 69.9589 | 72.8664 |

Catatan: `tarif_rp_per_kwh` konstan (1500.00) karena merupakan parameter simulasi eksplisit;
tidak ada indikator skor yang memakai tarif sebagai basis normalisasi tunggal (tarif hanya
pengali biaya). Tidak ada indikator skor pada dataset utama yang memicu `max==min`.

---

## 7. Hubungan antarvariabel (karakteristik sintetis)

Korelasi Pearson pada 30 record:

| Pasangan | Korelasi | Tafsir |
|---|---:|---|
| `target` vs `realisasi` | 0.0125 | Positif sangat lemah pada sampel seed 42 |
| `daya_watt` vs `baseline_kwh` | 0.9772 | Kuat (hubungan konstruksi formula) |
| `durasi` vs `frekuensi` | −0.0868 | Negatif lemah (kecenderungan yang dirancang) |
| `target` vs `load proxy` | 0.3556 | Positif lemah–sedang (dirancang) |

Temuan jujur: korelasi `target`–`realisasi` yang dirancang positif melalui variabel laten
`disiplin_hemat` ternyata **sangat lemah** pada dataset seed 42. Ini karakteristik sampel sintetis
yang perlu dicatat, bukan bukti hubungan empiris maupun kegagalan program. `daya_watt`–`baseline_kwh`
kuat karena baseline memang dihitung dari daya dan durasi.

**Semua korelasi di atas hanya karakteristik data sintetis, bukan bukti kausalitas/empiris.**

---

## 8. Normalisasi, `max==min`, pembagian nol, outlier, dan satuan

| Pemeriksaan | Hasil |
|---|---|
| BENEFIT `max==min` → skor 50 tanpa pembagian nol | PASS |
| COST `max==min` → skor 50 tanpa pembagian nol | PASS |
| BENEFIT normal (30 dalam 10..50) = 50 | PASS |
| COST normal (30 dalam 10..50) = 50 | PASS |
| Indikator daya konstan pada data uji → semua skor 50 | PASS |
| Catatan `daya_watt max==min` dilaporkan | PASS |
| `INVALID` dan `DATA_INCOMPLETE` dihitung terpisah; hanya `VALID` diskor | PASS |
| Record `INVALID` tidak diberi skor | PASS |
| Record `DATA_INCOMPLETE` tidak diberi skor 0 | PASS |
| Ranking hanya memuat record `VALID` | PASS |
| Satuan biaya `Rp = kWh_setelah × tarif Rp/kWh` konsisten | PASS |
| Frekuensi tidak dikalikan ganda ke energi | PASS |
| Dataset utama tidak memicu aturan `max==min` | PASS |

Outlier daya (aturan IQR 1.5):
`Q1=83.3`, `Q3=409.3`, `IQR=326.0`, pagar `[-405.7, 898.3]`.
Outlier terdeteksi: **ID 29** (daya 5000 W). Ini disengaja sebagai uji high-load, bukan data rusak.
ID 30 (5 W) berada di batas bawah tetapi tidak melewati pagar IQR.

---

## 9. Analisis sensitivitas bobot (WHAT-IF)

Indikator skor tidak berubah; hanya cara agregasi yang diubah pada skenario terpisah.
Bobot baseline tidak dimodifikasi. Enam skenario:

| Skenario | M1 daya/durasi/frek | M2 potensi/gap/biaya | Bobot modul M1/M2 |
|---|---|---|---|
| BASELINE | 35/40/25 | 40/35/25 | 50/50 |
| EQUAL_INTERNAL | 33.33/33.33/33.33 | 33.33/33.33/33.33 | 50/50 |
| POWER_AND_SAVINGS | 50/40/10 | 55/25/20 | 50/50 |
| DURATION_AND_GAP | 20/60/20 | 25/50/25 | 50/50 |
| MODULE_M1_70 | 35/40/25 | 40/35/25 | 70/30 |
| MODULE_M2_70 | 35/40/25 | 40/35/25 | 30/70 |

Top-5 peringkat aktual:

| Skenario | Top-5 (ID dan skor) |
|---|---|
| BASELINE | 30(77.50), 19(76.92), 9(76.80), 6(76.80), 10(75.76) |
| EQUAL_INTERNAL | 19(80.56), 9(80.26), 6(80.18), 30(80.00), 16(79.33) |
| POWER_AND_SAVINGS | 30(71.50), 11(69.52), 19(69.35), 9(69.24), 6(69.21) |
| DURATION_AND_GAP | 30(85.50), 6(83.93), 9(83.84), 11(83.50), 19(83.29) |
| MODULE_M1_70 | 30(84.50), 9(84.30), 6(83.99), 10(83.79), 19(83.60) |
| MODULE_M2_70 | 30(70.50), 19(70.24), 6(69.61), 23(69.58), 24(69.58) |

Perubahan peringkat relatif terhadap baseline:

| Skenario | Spearman | Posisi berubah | Bergerak ≥3 | Delta maks | Masuk top-5 | Keluar top-5 |
|---|---:|---:|---:|---:|---|---|
| EQUAL_INTERNAL | 0.9720 | 20 | 10 | 5 | 16 | 10 |
| POWER_AND_SAVINGS | 0.9684 | 23 | 7 | 6 | 11 | 10 |
| DURATION_AND_GAP | 0.9702 | 21 | 3 | 8 | 11 | 10 |
| MODULE_M1_70 | 0.9546 | 24 | 8 | 6 | – | – |
| MODULE_M2_70 | 0.9123 | 25 | 12 | 8 | 23, 24 | 9, 10 |

Contoh pergerakan besar (delta posisi; positif = naik/turun sesuai tanda):

- `DURATION_AND_GAP`: ID 1 turun 8 posisi; ID 12 naik 4.
- `MODULE_M1_70`: ID 23 dan 24 naik 6; ID 5 turun 6; komposisi top-5 tetap.
- `MODULE_M2_70`: ID 10 turun 8; ID 23 dan 24 naik 8; ID 9, 10 keluar top-5, ID 23, 24 masuk.
- `POWER_AND_SAVINGS`: ID 1 turun 6; ID 12 naik 4.

Interpretasi:

- Ujung atas peringkat cukup robust: **ID 30 selalu peringkat 1** dan ID 19/9/6 konsisten berada di
  kelompok atas pada semua skenario.
- Urutan tengah dan pasangan tie (ID 23/24 identik) sensitif terhadap bobot modul dan indikator.
  Pergeseran terbesar terjadi saat bobot M2 dinaikkan ke 70% (Spearman 0.9123, delta maks 8).
- Karena itu, hasil peringkat sebaiknya dibaca sebagai **band/kelompok**, bukan urutan presisi,
  kecuali bobot baseline telah disepakati sebagai asumsi simulasi.

---

## 10. Temuan, keterbatasan, dan rekomendasi

Temuan:

1. Dataset utama lolos seluruh validasi struktur, tipe, rentang, kategori, status, dan turunan.
2. Rekalkulasi independen M1/M2/S identik dengan implementasi (selisih 0).
3. Aturan `max==min` dan pembagian nol aman; `INVALID`/`DATA_INCOMPLETE` tidak diskor.
4. Outlier ID 29 dan edge case ID 23/24, 26, 27, 28, 30 berperilaku sesuai rancangan.
5. Peringkat baseline tidak kebal bobot; stabilitas tinggi tetapi bukan invarian.

Keterbatasan:

- Hanya 30 record sintetis; tidak representatif untuk populasi atau uji signifikansi.
- Normalisasi min–maks bergantung komposisi dataset; skor tidak boleh dibandingkan lintas dataset.
- Korelasi yang dilaporkan adalah karakteristik generator, bukan bukti empiris/kausal.
- Analisis sensitivitas hanya mengubah agregasi bobot dengan skor indikator tetap; bukan
  renormalisasi ulang dataset atau perubahan formula indikator.
- Tie-break memakai M1 lalu ID, sehingga pasangan identik (23/24) selalu berurutan menurut ID.

Rekomendasi:

- Laporkan bobot sebagai asumsi simulasi dan sertakan hasil sensitivitas saat menyimpulkan peringkat.
- Gunakan kelompok/band prioritas untuk keputusan, bukan posisi tunggal, terutama untuk urutan tengah.
- Dokumentasikan ID 29 sebagai outlier yang disengaja; jangan menghapusnya tanpa persetujuan pemilik tahap.
- Jika hubungan target–realisasi ingin lebih kuat, generator dapat ditinjau pada tahap terpisah;
  jangan mengubah dataset tahap ini secara diam-diam.
- Jangan mengklaim validitas empiris, fairness, diagnosis, keamanan, atau standar profesional.

---

## 11. Status bukti

- Build normal: **PASS** (`g++` exit 0, tanpa warning).
- Uji validasi & sensitivitas: **PASS** (`checks=45 failures=0`).
- ASan/UBSan: **PASS** (tanpa leak/UB).
- Bobot baseline: **tidak diubah**.
- Dokumentasi terkait: `docs/validation_report.md` (ringkasan), `docs/data_dictionary.md`,
  `docs/m1_method.md`, `docs/m2_method.md`.
