# PROJECT_SPEC — K02 Pemantauan dan Optimalisasi Konsumsi Energi

## 1. Identitas
- Kelompok: **K02**
- Tema: **Pemantauan dan optimalisasi konsumsi energi**
- Modul: **M1-Pemantauan** dan **M2-Optimalisasi**
- Formula skor akhir: `S = 0.50*M1 + 0.50*M2`
- Implementasi utama: **C++17 console app** (g++, standard library)
- Dataset: tepat **30 record sintetis/fiktif**, seed default `42` (reproducible)

## 2. Sumber dan kecocokan
- Sumber yang diperiksa di workspace: `00_README.md`, `01_analisis_spesifikasi.md` s.d. `12_dokumentasi_demo_audit.md`.
- Dokumen sumber pembagian kelompok/workbook data dictionary eksternal: **tidak ditemukan** di `/workspaces/K02uaspraktik1` maupun `/workspaces`.
- Tindakan: spesifikasi kasus K02 disalin dari `01_analisis_spesifikasi.md` (sesuai instruksi tahap 01). Bobot/formula tidak diubah. Jika dosen menyediakan workbook resmi, perlu dicocokkan ulang.

## 3. Masalah
Pemantauan konsumsi energi peralatan sering dilakukan manual sehingga sulit membandingkan pemakaian, mengestimasi potensi penghematan, dan memprioritaskan tindakan hemat energi secara konsisten.

## 4. Tujuan
- Mencatat dan menampilkan 30 data sintetis konsumsi energi peralatan.
- Menghitung skor pemantauan (M1) dan optimalisasi (M2) secara transparan.
- Menghasilkan ranking prioritas optimalisasi energi berdasarkan skor akhir.
- Mendemonstrasikan enam materi algoritma/struktur data RPS secara terintegrasi.

## 5. Aktor
- **Pengguna/operator (mahasiswa/dosen penguji):** menjalankan menu, melihat data, menjalankan hitung/ranking, mencari data, melihat undo stack, menyimpan/memuat file.
- **Sistem (aplikasi console):** memvalidasi data, menghitung skor, mengelola linked list/stack, menampilkan hasil.

## 6. Ruang lingkup
**Termasuk:**
- Dataset sintetis 30 record peralatan/entitas energi (fiktif).
- Perhitungan M1, M2, S, kategori, ranking, pencarian, CRUD terbatas pada linked list in-memory.
- Penyimpanan/muat data ke file teks/CSV sederhana (lokal workspace).
- Demo web statis (HTML/CSS/JS) sebagai antarmuka uji parity (tahap 12).

**Di luar ruang lingkup (non-fitur):**
- Koneksi ke perangkat IoT/smart meter nyata, database eksternal, API berbayar.
- Klaim tarif listrik resmi, rekomendasi teknis/kelistrikan nyata, atau bukti empiris.
- Autentikasi pengguna nyata, multi-user, deployment server/backend.
- Penggunaan `std::sort`, `std::find`, `std::list`, `std::stack` sebagai pengganti implementasi manual.

## 7. Kebutuhan fungsional
- F1. Memuat/menghasilkan 30 record sintetis (seed 42) dengan field lengkap.
- F2. Menampilkan seluruh data dan status validasi (`VALID`, `DATA_INCOMPLETE`, `INVALID`).
- F3. Validasi input: cek kosong/tidak diketahui, cek rentang/tipe; record invalid/incomplete tidak masuk ranking.
- F4. Menghitung skor indikator M1 (COST) dengan normalisasi min–maks pada 30 record dataset/skenario sama.
- F5. Menghitung skor indikator M2 (BENEFIT/COST) termasuk potensi penghematan (tidak negatif) dan kesenjangan target.
- F6. Menghitung `M1`, `M2`, `S = 0.50*M1 + 0.50*M2`, menampilkan 2 desimal (presisi internal disimpan).
- F7. Mengurutkan ranking secara manual (Selection Sort) berdasarkan S desc; tie-breaker ditentukan eksplisit.
- F8. Mencari record berdasarkan kunci (mis. ID/nama) menggunakan Linear Search manual.
- F9. CRUD dasar pada Linked List manual (tambah/ubah/hapus/tampil) dengan pointer.
- F10. Stack LIFO manual untuk undo aksi tertentu (mis. undo tambah/hapus).
- F11. Menyimpan dan memuat dataset/hasil ke file lokal.
- F12. Menampilkan jejak call stack melalui pemanggilan fungsi bertingkat (bukti demonstrasi).

## 8. Kebutuhan nonfungsional
- Dapat dikompilasi dengan `g++ -std=c++17` di Codespaces.
- Deterministik untuk seed sama.
- Kode modular (fungsi/file terpisah), mudah diuji.
- Tidak menyimpan secret/kredensial/data pribadi.
- Output jelas, menyertakan status PASS/FAIL/NOT RUN untuk pengujian.

## 9. Definisi indikator (disalin dari spesifikasi K02, tidak diubah)

| Modul | Indikator | Bobot | Satuan | Arah | Rubrik/metode |
|---|---|---:|---|---|---|
| M1 | Daya peralatan | 35% | Watt | COST | Normalisasi COST min–maks; daya lebih rendah mendapat skor lebih tinggi |
| M1 | Durasi penggunaan | 40% | jam/hari | COST | Normalisasi COST min–maks |
| M1 | Frekuensi penggunaan | 25% | kali/hari | COST | Normalisasi COST min–maks |
| M2 | Potensi penghematan energi | 40% | kWh/bulan | BENEFIT | Energi baseline dikurangi energi setelah skenario hemat; tidak negatif; normalisasi BENEFIT |
| M2 | Kesenjangan terhadap target penghematan | 35% | % poin | COST | Nilai absolut selisih target dan penghematan simulasi; normalisasi COST |
| M2 | Biaya energi | 25% | Rp/bulan | COST | Konsumsi simulasi × tarif asumsi yang dinyatakan; normalisasi COST |

Catatan domain khusus:
- Tarif listrik adalah parameter simulasi eksplisit, bukan klaim tarif resmi.
- Konsumsi energi dapat dihitung sebagai `Watt/1000 * jam/hari * hari/periode * frekuensi` yang didefinisikan secara konsisten.
- Pastikan definisi frekuensi tidak dihitung ganda.

Agregasi:
- Untuk setiap modul, `M = Σ((bobot indikator/100) × skor indikator 0–100)`.
- Jumlah bobot indikator per modul harus tepat 100% (M1: 35+40+25=100; M2: 40+35+25=100).
- Skor akhir: `S = 0.50*M1 + 0.50*M2`.
- Formula akhir diterapkan setelah modul valid.

## 10. Aturan konversi skor numerik
- BENEFIT: `score = 100 * (x - min) / (max - min)`.
- COST: `score = 100 * (max - x) / (max - min)`.
- URGENCY: diperlakukan seperti BENEFIT (nilai lebih besar = prioritas lebih tinggi).
- Jika `max == min`, tetapkan skor 50 untuk seluruh record indikator tersebut dan jelaskan di output/log.
- Ordinal urgency level 0–4: 0, 25, 50, 75, 100. Ordinal cost level 0–4: 100, 75, 50, 25, 0.
- Normalisasi min–maks dilakukan di antara 30 record dalam satu dataset dan satu skenario yang sama. Jangan bandingkan skor lintas kelompok seolah-olah skala mentahnya identik.
- Kategori menggunakan rubrik eksplisit per kelompok. Kategori yang belum didefinisikan harus dilaporkan sebagai asumsi yang disetujui sebelum simulasi, bukan diberi angka diam-diam.

## 11. Status data / validasi record
| Status | Arti | Perlakuan |
|---|---|---|
| `VALID` | Semua field wajib ada, tipe/rentang valid, dapat dihitung | Masuk perhitungan normalisasi/ranking |
| `DATA_INCOMPLETE` | Ada field wajib kosong/tidak diketahui | **Tidak** diberi skor 0; **tidak** masuk ranking; ditampilkan sebagai incomplete |
| `INVALID` | Nilai di luar rentang/tipe salah/inkonsisten (mis. negatif, persentase > 100) | **Tidak** masuk ranking; ditampilkan sebagai invalid dengan alasan |

Aturan tambahan:
- Data kosong/tidak diketahui = `DATA_INCOMPLETE`, bukan skor 0.
- Nilai di luar rentang = `INVALID`.
- Jangan masukkan record invalid/incomplete ke ranking akhir.
- Potensi penghematan energi tidak boleh negatif (jika baseline < skenario hemat, clamp ke 0 dan catat asumsi/validasi).
- Kesenjangan target = nilai absolut selisih target dan penghematan simulasi (% poin).

## 12. Asumsi simulasi (harus dinyatakan eksplisit di program/laporan)
- Tarif listrik: parameter asumsi (mis. Rp/kWh) yang ditampilkan; bukan tarif resmi.
- Periode biaya: bulanan (mis. 30 hari) — konsisten untuk semua record.
- Definisi frekuensi: jumlah sesi penggunaan per hari; durasi adalah jam per sesi/hari sesuai definisi yang dipilih dan **tidak dihitung ganda**.
- Target penghematan: persentase asumsi per record/skenario (dinyatakan dalam data).
- Rubrik kategori skor (asumsi awal, harus dikonfirmasi sebelum simulasi final): `S >= 80` Sangat Baik, `65 <= S < 80` Baik, `50 <= S < 65` Cukup, `S < 50` Perlu Optimalisasi. (Label kategori bersifat simulasi internal.)

## 13. Input — Proses — Output
**Input:**
- Dataset 30 record sintetis (file/hasil generator) dengan field: id, nama_peralatan, daya_watt, durasi_jam_per_hari, frekuensi_kali_per_hari, potensi_penghematan_kwh_bulan, target_penghematan_persen, realisasi_penghematan_persen, biaya_energi_rp_bulan (atau komponen hitung), status/flag.
- Parameter simulasi: seed=42, tarif Rp/kWh, hari/periode, target.

**Proses:**
- Load/generate data -> validasi -> simpan ke linked list.
- Hitung indikator M1/M2 (normalisasi min–maks) -> agregasi M1,M2,S.
- Sort ranking manual -> search manual -> operasi CRUD+stack undo -> simpan/muat file.

**Output:**
- Tabel data + status.
- Tabel skor indikator/modul/akhir (2 desimal).
- Ranking VALID record.
- Hasil pencarian, log aksi/undo, file output.

## 14. Risiko dan mitigasi
| Risiko | Mitigasi |
|---|---|
| Big Pickle limit/tidak tersedia | FULL STOP, catat di PROGRESS.md, jangan ganti model |
| Kuota Codespaces habis | FULL STOP, simpan lokal, jangan upgrade |
| Definisi frekuensi ganda menyebabkan konsumsi salah | Definisi konsisten tertulis di spec/kode/laporan |
| max==min pada indikator | Skor 50 semua record + catatan |
| Data invalid masuk ranking | Filter status VALID sebelum normalisasi/ranking |
| Publikasi tanpa izin | Jangan push/public; catat PUBLISH_BLOCKED |

## 15. Batasan
- Hanya C++17 + standard library; tanpa library eksternal berbayar.
- Tanpa `std::sort`, `std::find`, `std::list`, `std::stack` untuk menggantikan implementasi manual.
- Dataset tepat 30 record sintetis fiktif; seed 42; reproducible.
- Tarif/parameter energi adalah asumsi simulasi, bukan tarif resmi/klaim empiris.
- Tidak ada backend/database/IoT nyata; demo web statis hanya untuk parity uji.
- Full gratis (Codespaces kuota gratis, GitHub Pages gratis); FULL STOP jika ada indikasi biaya.
- Satu-satunya AI: Big Pickle via OpenCode.

## 16. Acceptance criteria (tahap 01)
- [x] `PROJECT_SPEC.md` ada dan memuat masalah, tujuan, aktor, ruang lingkup, fitur/non-fitur, kebutuhan fungsional/nonfungsional, IPO, status data, risiko, batasan, acceptance criteria.
- [x] Definisi indikator K02 (bobot/satuan/arah/formula/catatan) tersalin tanpa perubahan bobot.
- [x] Pemetaan 6 materi RPS ke fungsi aplikasi nyata ada.
- [x] Status record `VALID`, `DATA_INCOMPLETE`, `INVALID` didefinisikan.
- [x] `AGENTS.md` dan `PROGRESS.md` (12 tahap) dibuat.
- [x] Tidak ada coding fitur aplikasi pada tahap ini.

## 17. Pemetaan 6 materi RPS ke fungsi aplikasi nyata

| Materi RPS | Wujud nyata di aplikasi K02 | Lokasi/fungsi rencana |
|---|---|---|
| Sorting manual (Selection Sort) | Mengurutkan ranking record VALID berdasarkan skor akhir `S` desc (tie-breaker: M2 desc lalu ID asc) | `sortRankingByScore()` / modul ranking; dipanggil dari menu "Lihat Ranking" |
| Searching manual (Linear Search) | Mencari peralatan berdasarkan `id` atau nama pada linked list/array record | `searchById()` / `searchByName()`; menu "Cari Data" |
| Pointer | Navigasi node linked list, passing record ke fungsi hitung/validasi, swap saat sorting | parameter pointer/referensi di fungsi hitung, CRUD, sort |
| Linked List manual | Struktur data utama penyimpanan 30 record in-memory; node berisi record + `next` | `struct Node { Record data; Node* next; }`; CRUD/tampil |
| Stack LIFO manual | Riwayat aksi untuk undo (push saat tambah/hapus/edit; pop saat undo) | `struct ActionStack` dengan array/manual top; menu "Undo" |
| Call Stack (pemanggilan fungsi bertingkat) | Rantai panggil: `main()` -> `menu()` -> `prosesRanking()` -> `hitungSkor()` -> `normalisasiIndikator()`; jejak dapat ditampilkan/log | fungsi bertingkat; opsi demo call stack/log |
