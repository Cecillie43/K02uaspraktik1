# K02 — Pemantauan dan Optimalisasi Konsumsi Energi

Proyek UAS Praktik 1, Kelompok **K02**. Implementasi utama: **aplikasi console C++17**
(`g++`, standard library) dengan dataset sintetis tepat **30 record** (seed `42`).
Demo web statis (`web/`) tersedia sebagai antarmuka uji HTML/CSS/JavaScript dan **bukan**
pengganti implementasi C++17.

> Dataset sepenuhnya fiktif. Formula, bobot, tarif (1500 Rp/kWh), periode (30 hari), dan rubrik
> adalah **asumsi simulasi UAS** — bukan tarif resmi, rekomendasi teknis/kelistrikan, diagnosis,
> standar keselamatan, atau bukti empiris.

## Fitur

- Memuat 30 record sintetis dari `data/dataset_synthetic.csv` (header 12 kolom).
- Validasi status: `VALID`, `DATA_INCOMPLETE` (field kosong/tidak diketahui), `INVALID` (di luar rentang).
- CRUD pada **linked list manual** (tambah, tampil, ubah, hapus).
- Hitung **M1** (daya 35%, durasi 40%, frekuensi 25%) dan **M2** (potensi 40%, gap target 35%, biaya 25%).
- Skor akhir `S = 0.50·M1 + 0.50·M2`, tampilan 2 desimal, presisi internal `double`.
- **Ranking** dengan **Selection Sort manual** (S desc, M1 desc, ID asc), hanya record `VALID`.
- **Linear Search manual** berdasarkan ID atau substring nama (case-insensitive).
- **Stack LIFO manual** untuk riwayat aksi + undo (ADD/UPDATE/DELETE), kapasitas tetap + overflow.
- Simpan/muat CSV dengan escaping, presisi round-trip, dan muat *transactional*.
- **Call stack** nyata: `showRanking -> buildRanking -> calculateScores/selectionSortRanking`.

## Kebutuhan

- Linux/Codespaces dengan `g++` yang mendukung **C++17**.
- Tidak ada library eksternal, database, API berbayar, atau layanan pihak ketiga.
- Opsional untuk uji parity web: Node.js (hanya untuk menjalankan `tools/parity_check.mjs`).

## Build dan jalankan (Codespaces)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Isrc \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp \
  src/scoring.cpp src/algorithms.cpp src/stack.cpp src/app.cpp src/main.cpp \
  -o k02_app

./k02_app
```

Saat aplikasi mulai, pilih menu **10 (Muat dari CSV)** lalu tekan Enter untuk memuat
`data/dataset_synthetic.csv`, kemudian **5 (Hitung skor)** dan **6 (Ranking)**.

### Menu

| Opsi | Fungsi |
|---:|---|
| 1 | Tambah record |
| 2 | Tampil semua record |
| 3 | Ubah record |
| 4 | Hapus record |
| 5 | Hitung skor M1/M2/S |
| 6 | Tampilkan ranking |
| 7 | Cari record (ID/nama) |
| 8 | Riwayat aksi (Stack LIFO) + Undo |
| 9 | Simpan ke CSV |
| 10 | Muat dari CSV |
| 11 | Keluar |

## Dataset

- File: `data/dataset_synthetic.csv` — **tepat 30 record**, seluruhnya `VALID`, `data_origin=SYNTHETIC`, `seed=42`.
- Header: `id,nama_peralatan,daya_watt,durasi_jam_per_hari,frekuensi_kali_per_hari,target_penghematan_persen,realisasi_penghematan_persen,hari_per_periode,tarif_rp_per_kwh,status,data_origin,seed`.
- Catatan domain: `durasi_jam_per_hari` adalah total jam/hari (semua sesi), sehingga **frekuensi tidak dikalikan ganda** ke energi.
- Regenerasi (deterministik, seed 42):

```bash
g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data
./generate_data
```

Detail kolom/turunan/edge case: `docs/data_dictionary.md`.

## Rumus skor

- Normalisasi min–maks pada record `VALID` dalam dataset/skenario yang sama.
- BENEFIT: `100·(x−min)/(max−min)`; COST: `100·(max−x)/(max−min)`.
- `max==min` ⇒ skor indikator **50** dan dicatat.
- Turunan M2: `baseline = W/1000 × jam/hari × hari/periode`; `setelah = baseline × (1−realisasi/100)`;
  `potensi = max(0, baseline−setelah)`; `gap = |target−realisasi|`; `biaya = setelah × tarif`.
- `M1 = 0.35·daya + 0.40·durasi + 0.25·frekuensi`;
  `M2 = 0.40·potensi + 0.35·gap + 0.25·biaya`; `S = 0.50·M1 + 0.50·M2`.
- `DATA_INCOMPLETE`/`INVALID` tidak diberi skor 0 dan tidak masuk ranking.

## Struktur folder

```text
.
├── src/                     # source C++17 utama (candidate, linked list, CSV, scoring, algoritma, stack, app, main)
├── tests/                   # unit/integration test C++17 (stage04-stage12)
├── tools/                   # generator data C++17 + script parity Node
├── data/                    # dataset sintetis + log build/test
├── docs/                    # dokumentasi teknis, metode, desain, validasi, audit, panduan demo
├── web/                     # demo web statis: index.html, style.css, app.js
├── PROJECT_SPEC.md          # spesifikasi proyek
├── TEST_PARITY.md           # bukti parity C++ vs web (7 vektor)
├── WEB_DEMO_URL.txt         # status URL demo (saat ini NOT VERIFIED)
└── PROGRESS.md              # log progres per tahap
```

## Enam materi RPS

Pemetaan lengkap ada di `docs/rps_mapping.md`. Ringkasnya:

| Materi | Wujud implementasi |
|---|---|
| Sorting manual | `selectionSortRanking` (Selection Sort, swap record) — `src/algorithms.cpp` |
| Searching manual | `linearSearchById`, `linearSearchByName` — `src/algorithms.cpp` |
| Pointer | `Node* head_/tail_/next`, traversal dan mutasi linked list — `src/linked_list.*`, `src/candidate.*` |
| Linked List manual | `LinkedList` singly linked list + CRUD — `src/linked_list.*` |
| Stack LIFO manual | `ActionStack` berbasis pointer `top_`, undo — `src/stack.*` |
| Call Stack | `showRanking -> buildRanking -> calculateScores/selectionSortRanking` — `src/algorithms.cpp`, `src/scoring.cpp` |

## Demo web statis

- Buka `web/index.html` langsung di browser (tanpa server/backend, dataset tertanam).
- Fitur: lihat 30 data, status validasi, hitung M1/M2/S, ranking top 10, cari ID/nama, tambah record uji.
- Logika JS mencerminkan C++17 dan diuji parity: lihat `TEST_PARITY.md` (**7/7 vektor PASS**).
- **Belum dipublikasikan.** `WEB_DEMO_URL.txt` berisi `NOT VERIFIED`; tidak ada URL yang dikarang.
  Publikasi GitHub Pages menunggu persetujuan eksplisit dan audit publikasi.

## Pengujian dan bukti

| Uji | Hasil | Bukti |
|---|---|---|
| Build aplikasi + semua test | PASS (exit 0) | `data/stage12_final_build.log` |
| Stage 04–11 | PASS (`80/26/49/65/75/79/189/45`, failures=0) | `data/stage12_final_tests.log` |
| ASan/UBSan stage 10 & 11 | PASS | `data/stage10_test_asan.log`, `data/stage11_validation_asan.log` |
| Smoke menu (load/skor/ranking/search/exit) | PASS | `data/stage12_smoke.log` |
| Parity C++ vs web | PASS, output identik | `data/stage12_parity_cpp.log`, `data/stage12_parity_web.log` |

Detail: `docs/test_report.md`, `docs/validation_report.md`, `docs/validation_sensitivity.md`,
`docs/final_audit.md`.

## Troubleshooting

- **Data tidak muncul setelah start**: pilih menu `10` lalu Enter (path default) untuk memuat CSV.
- **Build gagal `g++: command not found`**: gunakan Codespaces/instal toolchain C++17.
- **Warning `-Wunused-*`**: build harus bersih; periksa flag dan file test yang dikompilasi.
- **Hasil ranking berbeda setelah edit data**: normalisasi min–maks dihitung ulang dari record `VALID` saat ini.
- **Record tidak masuk ranking**: cek status; `DATA_INCOMPLETE`/`INVALID` memang tidak diskor.
- **Web dibuka via `file://`**: didukung karena tidak ada `fetch`/server; jika browser membatasi, gunakan static server lokal.
- **Ingin mengulang dataset**: jalankan generator seed 42 (hasil reproducible) atau menu `10` untuk memuat ulang.

## Keamanan, biaya, dan publikasi

- Tidak ada token/password/API key/secret di repository; dataset sintetis tanpa identitas nyata.
- Full gratis: C++17 standard library + file lokal + web statis tanpa dependensi/CDN.
- Repo remote terdeteksi, tetapi **belum ada push/publikasi GitHub Pages** pada tahap ini.
- Jika Codespaces/GitHub Pages meminta pembayaran/upgrade atau kuota gratis habis: berhenti (FULL STOP).

## Dokumentasi

- `docs/technical_report.md` — laporan teknis lengkap.
- `docs/demo_guide.md` — panduan/skenario demo UAS 8–12 menit.
- `docs/rps_mapping.md` — pemetaan enam materi RPS ke file/fungsi/bukti.
- `docs/data_dictionary.md` — kamus data & asumsi.
- `docs/m1_method.md`, `docs/m2_method.md`, `docs/algorithm_notes.md`, `docs/design.md` — metode/desain.
- `docs/test_plan.md`, `docs/test_report.md` — rencana & hasil pengujian.
- `docs/validation_report.md`, `docs/validation_sensitivity.md` — validasi & sensitivitas.
- `docs/final_audit.md` — audit akhir kode/STL/keamanan/publikasi.
