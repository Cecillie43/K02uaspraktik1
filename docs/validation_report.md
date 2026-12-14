# VALIDATION REPORT — K02 (Tahap 11)

Kelompok: **K02 — Pemantauan dan Optimalisasi Konsumsi Energi**
Dataset: `data/dataset_synthetic.csv` (30 record sintetis, seed 42)
Validator: `tests/stage11_test.cpp` (C++17)
Bukti: `data/stage11_validation.log`, `data/stage11_validation_asan.log`
Detail sensitivitas & tabel lengkap: `docs/validation_sensitivity.md`

> Data sepenuhnya sintetis. Formula/bobot/rubrik adalah rancangan simulasi UAS, bukan kebijakan
> resmi, standar keselamatan, diagnosis, rekomendasi klinis/agronomi, atau bukti empiris.

## 1. Hasil aktual

| Aspek | Hasil |
|---|---|
| Build normal (`g++ -std=c++17 -Wall -Wextra -pedantic`) | PASS, tanpa warning |
| Uji validasi & sensitivitas | PASS, `checks=45 failures=0` |
| Build + run ASan/UBSan | PASS, tanpa leak/UB |
| Struktur (30 record, header 12 kolom, tipe, ID unik, rentang) | PASS |
| Kategori (10 kategori, format `Zona-NN`) & status | PASS |
| `data_origin=SYNTHETIC`, `seed=42`, seluruh record `VALID` | PASS |
| Konsistensi turunan M2 (baseline/potensi/gap/biaya) | PASS, mismatch 0 |
| Rekalkulasi independen M1/M2/S vs aplikasi | PASS, mismatch 0, selisih maks 0 |
| Normalisasi `max==min` & pembagian nol | PASS (skor 50) |
| `INVALID`/`DATA_INCOMPLETE` tidak diskor | PASS |
| Outlier daya | ID 29 (5000 W) terdeteksi, disengaja |
| Bobot baseline tidak diubah | PASS |

Ringkasan skor: M1 `min=24.3478 max=95.8284 mean=82.4978`; M2 `min=29.6347 max=67.2202 mean=57.4200`;
S `min=44.0360 max=77.5007 mean=69.9589`. Peringkat baseline top-5: ID 30, 19, 9, 6, 10.

## 2. Temuan

1. Dataset utama konsisten dan dapat diproses aplikasi tanpa fatal/skip.
2. Perhitungan manual independen M1/M2/S identik dengan implementasi.
3. Aturan `max==min`, pembagian nol, dan status data berjalan sesuai spesifikasi.
4. Edge case sintetis (ID 23/24 tie, 26 durasi 24 jam, 27 realisasi 0%, 28 realisasi 95%,
   29 high-load, 30 peralatan kecil) berperilaku sesuai rancangan.
5. Korelasi `target`–`realisasi` hanya 0.0125 pada seed 42 (sangat lemah meski dirancang positif);
   `daya`–`baseline` kuat 0.9772. Ini karakteristik sampel sintetis, bukan bukti kausal.
6. Peringkat tidak kebal bobot: Spearman antar-skenario 0.9123–0.9720. ID 30 selalu peringkat 1,
   tetapi urutan tengah berubah; bobot M2 70% menggeser ID 9/10 keluar top-5 dan ID 23/24 masuk.

## 3. Keterbatasan

- Hanya 30 record sintetis; tidak representatif untuk populasi/uji signifikansi.
- Normalisasi min–maks bergantung komposisi dataset, tidak untuk perbandingan lintas dataset.
- Korelasi adalah karakteristik generator, bukan hubungan empiris/kausal.
- Sensitivitas hanya mengubah agregasi bobot dengan skor indikator tetap.
- Tie-break memakai M1 lalu ID, memengaruhi pasangan identik 23/24.

## 4. Rekomendasi

- Laporkan bobot sebagai asumsi simulasi dan sertakan analisis sensitivitas.
- Gunakan band/kelompok prioritas, bukan posisi tunggal, untuk urutan tengah.
- Pertahankan ID 29 sebagai outlier yang disengaja dan dokumentasikan.
- Tinjau generator pada tahap terpisah jika ingin memperkuat hubungan target–realisasi.
- Jangan mengklaim validitas empiris, fairness, diagnosis, keamanan, atau standar profesional.
