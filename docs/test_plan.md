# Test Plan — Tahap 10 (K02)

Konteks: UAS Praktik 1 K02 (Pemantauan dan Optimalisasi Konsumsi Energi), C++17 console app.
Lingkungan uji: Linux (Codespaces), g++ (C++17), `-Wall -Wextra -pedantic`.
Data: `data/dataset_synthetic.csv` (30 record sintetis, seed 42).

## Skenario pengujian

| ID | Tujuan | Prasyarat | Input/Langkah | Expected result | Actual result | Status |
|---|---|---|---|---|---|---|
| TP01 | CRUD tambah record valid | App state kosong | `addCandidateFromInput` record valid | Record masuk list, count bertambah, status VALID | Sesuai; `stage10_test` cek CRUD | PASS |
| TP02 | CRUD tolak ID duplikat | Record ID=1 sudah ada | Tambah lagi ID=1 | Ditolak, count tidak berubah | Ditolak, pesan duplikat | PASS |
| TP03 | CRUD ubah record by ID | Record ID=1 ada | Update nama/daya ID=1 | Field berubah, status tervalidasi ulang | Field berubah sesuai | PASS |
| TP04 | CRUD ubah ID tidak ditemukan | List berisi data | Update ID=999 | Ditolak dengan pesan jelas | Ditolak | PASS |
| TP05 | CRUD hapus by ID | Record ada / tidak ada | Hapus ID ada lalu ID 999 | Hapus sukses untuk ID ada; gagal jelas untuk ID tidak ada | Sesuai | PASS |
| TP06 | Validasi record incomplete | - | Nama kosong / field NaN / seed/hari kosong | Status `DATA_INCOMPLETE` + alasan, bukan skor 0 | Status DATA_INCOMPLETE | PASS |
| TP07 | Validasi record invalid & batas nilai | - | Daya 0.999/100000.001, durasi -0.1/24.1, target 101, realisasi -1, hari 367, tarif 0, origin non-SYNTHETIC; juga batas bawah/atas valid | Di luar rentang => `INVALID`; batas valid diterima | Sesuai semua batas | PASS |
| TP08 | Hitung M1 per indikator (COST) | 3 record VALID terkontrol | Nilai A(100,2,1), B(200,4,2), C(300,6,3) | Min-max COST benar; M1 A=100,B=50,C=0 | Sesuai (nilai presisi cocok) | PASS |
| TP09 | Hitung turunan M2 & skor M2 | Sama TP08, params 30 hari/1500 Rp/kWh | Baseline/setelah/potensi/gap/biaya lalu normalisasi | Turunan & M2 sesuai rumus K02 | Sesuai (potensi/gap/biaya/M2 cocok) | PASS |
| TP10 | Formula akhir S | Hasil TP08-09 | `S=0.50*M1+0.50*M2` untuk tiap VALID | Formula konsisten untuk semua record VALID | Konsisten (cek loop) | PASS |
| TP11 | Aturan max==min | 2 record nilai identik | Hitung skor | Semua indikator max==min => skor 50; catatan dijelaskan | M1=M2=S=50 + catatan max==min | PASS |
| TP12 | Record incomplete/invalid tidak masuk ranking | Campuran VALID/INCOMPLETE/INVALID | Hitung skor + ranking | Hanya VALID diskor/ranking; incomplete/invalid dihitung terpisah | VALID=1 masuk ranking; lain tidak | PASS |
| TP13 | Sorting Selection Sort manual + tie-break | 2 record tie S/M1 (ID 2 & 10) + kasus kosong/1 elemen | `selectionSortRanking` / `showRanking` | Urut desc S, tie M1 desc, ID asc (numeric-aware); kosong/1 aman | ID 2 sebelum 10; kosong/1 aman | PASS |
| TP14 | Searching Linear Search manual | Dataset 30 dimuat | Cari ID ada/tidak ada; nama substring case-insensitive ada/tidak ada | ID ketemu/null; nama kembalikan semua kecocokan | ID 17 ketemu, 999 null; "kulkas"=6, "KULKAS"=6, tidak ada=0 | PASS |
| TP15 | Pointer & linked list manual | List kosong | insert front/back/at, find, remove front/back/at/by id, traversal alamat | Struktur/pointer/head/tail/count benar; duplikat/indeks salah ditolak | Semua operasi sesuai; akhir kosong head/tail nullptr | PASS |
| TP16 | Stack LIFO manual + Undo | Stack kapasitas 2; AppState CRUD | push/pop/peek/overflow/snapshot; undo ADD/UPDATE/DELETE; undo saat kosong | LIFO benar; overflow ditolak; undo pulihkan state; kosong ditolak | Sesuai (termasuk urutan LIFO 2 aksi) | PASS |
| TP17 | Save/load CSV + round-trip | Dataset 30 / file rusak / file hilang | Simpan lalu muat; muat file rusak/field kurang/tidak ada; simpan ke dir tidak ada | Round-trip field identik; load rusak transactional (data aktif utuh); error tulis jelas | 30 record identik; data penjaga tetap utuh; error tulis ditolak | PASS |
| TP18 | Integritas dataset 30 sintetis | `data/dataset_synthetic.csv` | Muat, cek count/unik/status/origin/seed/rentang/turunan M2/tie 23-24/ranking | Tepat 30, ID unik, semua VALID+SYNTHETIC+seed42, rentang sesuai, relasi M2 konsisten, tie 23 sebelum 24 | Sesuai semua | PASS |
| TP19 | Call stack bertingkat | 2 record VALID | `showRanking` dengan CallTrace | Event ENTER/EXIT menunjukkan showRanking->buildRanking->selectionSortRanking | Nesting terverifikasi | PASS |
| TP20 | Menu console & input aman | `runMenu` dengan input stream | Load+skor+ranking+tampil; input kosong/nonangka/di luar rentang; EOF | Tidak crash/loop tak berujung; pesan jelas; keluar normal | Exit 0; pesan validasi tampil; EOF aman | PASS |
| TP21 | Clean build C++17 + warning ketat | Source + tests | `g++ -std=c++17 -Wall -Wextra -pedantic ...` | Build sukses tanpa warning/error | Semua target utama/stage test build exit 0 | PASS |
| TP22 | ASan/UBSan stage10 | Build ASan tersedia | `-fsanitize=address,undefined` compile+run stage10 | Tanpa leak/UB/runtime error | `checks=189 failures=0`, exit 0, tanpa laporan sanitizer | PASS |
| TP23 | Regresi tahap 04-09 | Test tahap sebelumnya | Compile+run stage04-09 test | Semua PASS | 04=80 PASS,05=26 PASS,06=49 PASS,07=65 PASS,08=75 PASS,09=79 PASS | PASS |
| TP24 | Smoke app kosong (operasi list kosong) | `k02_app` | Menu tampil/ubah/hapus/skor/ranking/cari/riwayat pada list kosong lalu keluar | Pesan "list kosong/belum ada aksi" tanpa crash | Pesan aman tampil, keluar normal | PASS |
| TP25 | Web vs C++ parity | `web/` belum ada | Bandingkan M1/M2/S/ranking/search/status invalid-incomplete | Harus dibandingkan bila web ada | Web belum dibuat (tahap 12) | NOT RUN |

## Cakupan yang dipetakan

- CRUD: TP01-TP05
- Validasi/status data: TP06-TP07, TP12
- M1/M2/formula: TP08-TP10, TP18
- Sorting/ranking: TP11-TP13, TP18
- Searching: TP14
- Pointer/linked list: TP15
- Stack/undo: TP16
- Save/load: TP17
- 30 record/ID unik/rentang/kategori/relasi: TP18
- Call stack: TP19
- Menu/input aman: TP20, TP24
- Build/ASan/regresi: TP21-TP23
- Web parity: TP25 (PASS tahap 12: 7/7 vektor identik; lihat `TEST_PARITY.md`; deploy NOT RUN)
