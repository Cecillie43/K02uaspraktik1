# Metode M1 — Pemantauan Konsumsi Energi (K02)

Dokumen tahap 06. Modul **M1-Pemantauan** saja (belum integrasi UI akhir). Implementasi C++17 di `src/scoring.h` / `src/scoring.cpp`.

## 1. Tujuan
M1 mengukur kondisi pemantauan konsumsi energi peralatan dari sisi beban pemakaian: daya, durasi, dan frekuensi. Skor lebih tinggi berarti pemakaian **lebih rendah/lebih efisien** (arah COST).

## 2. Indikator, bobot, satuan, arah (sesuai spesifikasi K02)

| Indikator | Field | Bobot | Satuan | Arah | Fungsi konversi |
|---|---|---:|---|---|---|
| Daya peralatan | `daya_watt` | 35% | Watt | COST | `scoreDayaWatt()` |
| Durasi penggunaan | `durasi_jam_per_hari` | 40% | jam/hari | COST | `scoreDurasiJamPerHari()` |
| Frekuensi penggunaan | `frekuensi_kali_per_hari` | 25% | kali/hari | COST | `scoreFrekuensiKaliPerHari()` |

Total bobot = 35 + 40 + 25 = **100%**.

## 3. Rumus

### 3.1 Normalisasi COST (per indikator)
Untuk nilai `x` dengan `min`/`max` dari record **VALID** pada dataset/skenario yang sama:

```text
jika max == min: skor = 50
jika max != min: skor = 100 * (max - x) / (max - min)
```

Sifat: nilai minimum (paling hemat) -> 100; nilai maksimum (paling boros) -> 0.

### 3.2 Agregasi M1
```text
M1 = (0.35 * skor_daya) + (0.40 * skor_durasi) + (0.25 * skor_frekuensi)
```

Presisi internal `double` disimpan tanpa pembulatan antar langkah. Pembulatan hanya saat tampilan (2 desimal).

## 4. Aturan data / validasi

- `VALID`: lengkap dan dalam rentang -> ikut min/max dan dihitung M1.
- `DATA_INCOMPLETE`: field wajib kosong/tidak diketahui (`NaN`/`-1`/string kosong) -> **bukan skor 0**, tidak ikut min/max, tidak diberi M1.
- `INVALID`: di luar rentang/tipe salah/data_origin bukan `SYNTHETIC` -> tidak ikut ranking/perhitungan.
- Rentang M1: daya 1..100000 W, durasi 0..24 jam/hari, frekuensi 0..1000 kali/hari.
- `max == min` pada indikator: semua record VALID mendapat skor 50 untuk indikator itu dan dicatat di `notes`.

## 5. Contoh perhitungan manual

Contoh dataset kecil (3 record VALID), min/max dihitung dari record VALID:

| ID | Daya (W) | Durasi (jam/hari) | Frekuensi (kali/hari) |
|---|---:|---:|---:|
| A | 100 | 2 | 1 |
| B | 500 | 10 | 5 |
| C | 300 | 6 | 3 |

Min/max: daya 100/500, durasi 2/10, frekuensi 1/5.

Record A (semua minimum = terbaik COST):
- skor_daya = 100*(500-100)/(500-100) = 100
- skor_durasi = 100*(10-2)/(10-2) = 100
- skor_frekuensi = 100*(5-1)/(5-1) = 100
- M1 = 0.35*100 + 0.40*100 + 0.25*100 = **100.00**

Record B (semua maksimum = terburuk COST):
- skor_daya = 100*(500-500)/(500-100) = 0
- skor_durasi = 100*(10-10)/(10-2) = 0
- skor_frekuensi = 100*(5-5)/(5-1) = 0
- M1 = **0.00**

Record C (tengah):
- skor_daya = 100*(500-300)/(500-100) = 50
- skor_durasi = 100*(10-6)/(10-2) = 50
- skor_frekuensi = 100*(5-3)/(5-1) = 50
- M1 = 0.35*50 + 0.40*50 + 0.25*50 = **50.00**

Contoh campuran bobot (uji):
- skor_daya=80, skor_durasi=60, skor_frekuensi=40
- M1 = 0.35*80 + 0.40*60 + 0.25*40 = 28 + 24 + 10 = **62.00**

Contoh dari dataset aktual (seed 42, 30 record):
- Min/max aktual: daya 5..5000 W, durasi 1..24 jam/hari, frekuensi 1..6 kali/hari.
- ID30 (Lampu LED Zona-30): daya 5, durasi 1, frekuensi 2.
  - skor_daya = 100*(5000-5)/(5000-5) = 100
  - skor_durasi = 100*(24-1)/(24-1) = 100
  - skor_frekuensi = 100*(6-2)/(6-1) = 80
  - M1 = 0.35*100 + 0.40*100 + 0.25*80 = **95.00**

## 6. Lokasi fungsi (bukti kode)

- `scoreBenefit/scoreCost/scoreUrgency` (konversi generik, aturan max==min=50): `src/scoring.cpp`.
- `scoreDayaWatt`, `scoreDurasiJamPerHari`, `scoreFrekuensiKaliPerHari` (konversi per indikator M1): `src/scoring.cpp`.
- `aggregateM1` (bobot 35/40/25): `src/scoring.cpp`.
- `calculateM1` (filter VALID, min/max, normalisasi, agregasi): `src/scoring.cpp`.
- `calculateScores` memanggil fungsi M1 yang sama untuk konsistensi dengan pipeline penuh: `src/scoring.cpp`.

## 7. Uji

File: `tests/stage06_test.cpp` (C++17). Log: `data/stage06_test.log`.

Cakupan:
- nilai min/maks/tengah per indikator COST;
- batas `max==min` => skor 50 + catatan;
- contoh hitung manual agregasi (62.0) dan bobot total 100%;
- data kosong;
- data campuran VALID/DATA_INCOMPLETE/INVALID (incomplete/invalid tidak diberi skor M1);
- dataset aktual 30 record (`data/dataset_synthetic.csv`) termasuk ID30/ID26/ID29.

Hasil aktual: **PASS** (`SUMMARY checks=43 failures=0`).

## 8. Asumsi dan keterbatasan

- Tarif/parameter energi bukan bagian M1 (M1 hanya daya/durasi/frekuensi).
- Normalisasi min-max bersifat relatif terhadap record VALID dalam dataset/skenario yang sama; bukan standar absolut.
- Dataset sintetis (seed 42), bukan pengukuran nyata; hasil bukan rekomendasi teknis.
- Kategori label (`Sangat Baik` s.d. `Perlu Optimalisasi`) adalah rubrik simulasi internal; belum ditetapkan sebagai kebijakan resmi.
- M1 tidak memasukkan potensi penghematan/biaya (itu M2).
