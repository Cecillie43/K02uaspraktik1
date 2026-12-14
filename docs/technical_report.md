# Laporan Teknis — K02 Pemantauan dan Optimalisasi Konsumsi Energi

Tanggal: 2026-12-14
Kelompok: **K02**
Implementasi utama: **C++17 console** (`g++`, standard library)
Dataset: `data/dataset_synthetic.csv` — 30 record sintetis, seed 42
Demo web: `web/` (HTML/CSS/JavaScript statis, bukan backend C++)

> Seluruh data fiktif. Formula/bobot/tarif/rubrik adalah asumsi simulasi UAS, bukan kebijakan
> resmi, standar keselamatan, diagnosis, rekomendasi klinis/agronomi, atau bukti empiris.

## 1. Masalah dan tujuan

Pemantauan konsumsi energi peralatan secara manual menyulitkan perbandingan pemakaian,
estimasi potensi penghematan, dan prioritas tindakan hemat energi yang konsisten.
Tujuan proyek: menyediakan aplikasi console yang memuat 30 record sintetis, memvalidasi status,
menghitung skor M1/M2/S secara transparan, dan menghasilkan ranking prioritas yang dapat diuji
serta didemonstrasikan.

## 2. Kebutuhan

Fungsional utama:

1. Muat/tampilkan 30 record sintetis beserta status (`VALID`/`DATA_INCOMPLETE`/`INVALID`).
2. CRUD pada linked list manual; validasi input dan rentang.
3. Hitung skor indikator M1 (COST) dan M2 (BENEFIT/COST) dengan normalisasi min–maks.
4. Hitung `M1`, `M2`, `S = 0.50·M1 + 0.50·M2`; tampilkan 2 desimal.
5. Ranking manual (Selection Sort) hanya record `VALID`.
6. Pencarian manual (Linear Search) berdasarkan ID/nama.
7. Stack LIFO manual untuk undo; simpan/muat CSV; bukti call stack bertingkat.

Nonfungsional: C++17 + standard library, deterministik seed 42, modular, dapat diuji,
tanpa secret/data pribadi, tanpa layanan berbayar.

## 3. Desain IPO dan flowchart

Desain lengkap dan 6 flowchart Mermaid ada di `docs/design.md`. Ringkasan IPO:

- **Input**: 30 record CSV (12 kolom) + parameter simulasi (`hari_per_periode=30`,
  `tarif=1500 Rp/kWh`, `seed=42`).
- **Proses**: load → validasi status → hitung turunan M2 → normalisasi min–maks → agregasi M1/M2
  → `S` → Selection Sort → tampil ranking; CRUD/search/stack/save-load pada linked list.
- **Output**: tabel data + status, rincian skor, ranking, hasil pencarian, riwayat/undo, file CSV.

## 4. Struktur data

- `Candidate` (`src/candidate.h`): field input, status/alasan, turunan M2, skor indikator, M1/M2/S.
  Nilai tidak diketahui memakai `NaN`/`-1`; validasi memetakan ke status.
- `Node { Candidate data; Node* next; }` dan `LinkedList` (`src/linked_list.*`): singly linked list
  dengan `head_`, `tail_`, `count_`; insert front/back/at, traversal, find/update/delete by ID,
  clear, destructor. Copy/move dinonaktifkan untuk mencegah double free.
- `RankedEntry` + `std::vector` untuk ranking (`src/algorithms.*`).
- `ActionStack` (`src/stack.*`): stack LIFO manual berbasis pointer `top_`, kapasitas tetap,
  menyimpan `ActionRecord` (ADD/UPDATE/DELETE + salinan `Candidate before`).

## 5. Formula M1, M2, dan skor akhir

Normalisasi pada record `VALID` dalam satu dataset/skenario:

- BENEFIT: `score = 100·(x−min)/(max−min)`.
- COST: `score = 100·(max−x)/(max−min)`.
- `max==min` ⇒ skor 50 untuk indikator tersebut + catatan.

Turunan M2 (`src/scoring.cpp`):

- `baseline_kwh = daya_watt/1000 × durasi_jam_per_hari × hari_per_periode`
- `energi_setelah_kwh = baseline_kwh × (1 − realisasi_penghematan_persen/100)`
- `potensi_penghematan_kwh = max(0, baseline_kwh − energi_setelah_kwh)` (BENEFIT)
- `kesenjangan_target = |target_penghematan_persen − realisasi_penghematan_persen|` (COST)
- `biaya_energi_rp = energi_setelah_kwh × tarif_rp_per_kwh` (COST)

Agregasi:

- `M1 = 0.35·skorDaya + 0.40·skorDurasi + 0.25·skorFrekuensi`
- `M2 = 0.40·skorPotensi + 0.35·skorGap + 0.25·skorBiaya`
- `S = 0.50·M1 + 0.50·M2`

Catatan domain: `durasi_jam_per_hari` adalah total jam/hari; **frekuensi tidak dikalikan ganda**
ke energi. Tarif adalah parameter simulasi eksplisit.

## 6. Generator data

`tools/generate_data.cpp` (C++17) memakai `std::mt19937` seed 42 dan variabel laten
(kategori, intensitas, efisiensi, disiplin hemat) untuk menghasilkan 30 record yang saling
berkorelasi secara terkontrol. Edge case sengaja disisipkan: ID 23/24 identik (tie-break),
ID 26 durasi 24 jam, ID 27 realisasi 0%, ID 28 realisasi 95%, ID 29 high-load 5000 W,
ID 30 peralatan kecil 5 W. Detail: `docs/data_dictionary.md`.

Reproduksibilitas: seed + algoritma sama ⇒ dataset sama (uji hash dua eksekusi seed 42).

## 7. Enam materi RPS

| Materi | Implementasi |
|---|---|
| Sorting manual | `selectionSortRanking` — Selection Sort manual, swap seluruh record, tie-break eksplisit |
| Searching manual | `linearSearchById`, `linearSearchByName` (substring case-insensitive) |
| Pointer | `Node* head_/tail_/next`, traversal/mutasi linked list, salinan record saat sort |
| Linked List manual | `LinkedList` singly linked list + CRUD manual |
| Stack LIFO manual | `ActionStack` pointer `top_`, push/pop/peek/overflow + undo |
| Call Stack | `showRanking -> buildRanking -> calculateScores/selectionSortRanking`, `CallTrace` ENTER/EXIT |

Pemetaan file/fungsi/bukti lengkap: `docs/rps_mapping.md`.

## 8. Implementasi

- `src/candidate.*`: model record, status, validasi rentang/tipe.
- `src/linked_list.*`: linked list dan operasi node/pointer.
- `src/csv_loader.*`: parsing CSV 12 kolom, header, kuot, validasi per baris, duplikat ID.
- `src/scoring.*`: normalisasi, turunan M2, agregasi M1/M2/S, aturan `max==min`.
- `src/algorithms.*`: Selection Sort, Linear Search, call trace, `buildRanking/showRanking`.
- `src/stack.*`: stack LIFO manual dan undo.
- `src/app.*`, `src/main.cpp`: menu 11 opsi, CRUD, scoring, ranking, search, undo, save/load.

Tie-break ranking aktual: `S` turun → `M1` turun → ID numerik naik (fallback leksikografis).

## 9. Pengujian (hasil aktual)

Build final dan seluruh test dijalankan ulang pada 2026-12-14:

| Uji | Hasil | Bukti |
|---|---|---|
| Build aplikasi + semua test | exit 0 | `data/stage12_final_build.log` |
| Stage 04 | 80 check, failures=0 | `data/stage12_final_tests.log` |
| Stage 05 | 26 check, failures=0 | idem |
| Stage 06 | 49 check, failures=0 | idem |
| Stage 07 | 65 check, failures=0 | idem |
| Stage 08 | 75 check, failures=0 | idem |
| Stage 09 | 79 check, failures=0 | idem |
| Stage 10 | 189 check, failures=0 | idem |
| Stage 11 | 45 check, failures=0 | idem |
| ASan/UBSan stage 10 & 11 | PASS, tanpa leak/UB | log ASan terkait |
| Smoke menu aplikasi | PASS | `data/stage12_smoke.log` |
| Parity C++ vs web (7 vektor) | PASS, output identik | `TEST_PARITY.md` |

Web parity: 5 vektor skor (ID 1, 17, 23, 29, 30) + 2 vektor status (`DATA_INCOMPLETE`, `INVALID`)
menghasilkan output identik. Ini bukan pengujian rendering DOM.

## 10. Validasi dan sensitivitas

- Struktur/tipe/rentang/kategori/status dataset: PASS; 30/30 record `VALID`.
- Konsistensi turunan M2: mismatch 0.
- Rekalkulasi independen M1/M2/S: 30/30 cocok, selisih maksimum 0.
- Statistik: M1 mean 82.4978; M2 mean 57.4200; S mean 69.9589 (seed 42).
- Sensitivitas bobot 6 skenario WHAT-IF: Spearman 0.9123–0.9720; ID 30 selalu peringkat 1;
  urutan tengah sensitif terhadap bobot. Bobot baseline tidak diubah.
- Korelasi `target`–`realisasi` 0.0125 (sangat lemah), `daya`–`baseline` 0.9772; karakteristik
  sintetis, bukan kausalitas.

Detail: `docs/validation_report.md`, `docs/validation_sensitivity.md`.

## 11. Keterbatasan

- 30 record sintetis; tidak representatif untuk populasi, uji signifikansi, atau klaim empiris.
- Normalisasi min–maks bergantung komposisi dataset; skor tidak untuk perbandingan lintas dataset.
- Formula/bobot/rubrik adalah rancangan simulasi UAS.
- Demo web statis bukan eksekusi C++/backend; parity hanya pada formula/status.
- ID 29 outlier daya disengaja; pasangan ID 23/24 identik menguji tie-break.
- Publikasi GitHub Pages belum dilakukan (menunggu persetujuan eksplisit); URL demo `NOT VERIFIED`.
