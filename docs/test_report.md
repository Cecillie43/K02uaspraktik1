# Test Report — Tahap 10 (K02)

Tanggal: 2026-12-14  
Lingkungan: Linux Codespaces, `g++` C++17, flag `-Wall -Wextra -pedantic` (+ `-fsanitize=address,undefined` untuk uji memori/UB).  
Model AI: Big Pickle via OpenCode (sesuai aturan). Tidak ada pergantian provider/model.

## Ringkasan

| Area | Hasil | Bukti |
|---|---|---|
| Clean build app + stage10 test | PASS | `g++ -std=c++17 -Wall -Wextra -pedantic ... -o k02_app` exit 0; build `stage10_test` exit 0 |
| Test fungsional/algoritma tahap 10 | PASS | `./stage10_test` -> `SUMMARY checks=189 failures=0 -> PASS` (`data/stage10_test.log`) |
| ASan/UBSan tahap 10 | PASS | `./stage10_test_asan` -> `SUMMARY checks=189 failures=0 -> PASS` (`data/stage10_test_asan.log`) |
| Regresi tahap 04-09 | PASS | 04:80, 05:26, 06:49, 07:65, 08:75, 09:79 (semua `failures=0`) |
| Smoke app/menu kosong | PASS | `printf '2\n3\n4\n5\n6\n7\n8\n11\n' | ./k02_app` keluar normal, pesan list kosong/riwayat kosong |
| Web parity | PASS | `TEST_PARITY.md`: 7/7 vektor (5 skor + 2 status) identik C++ vs web; log `data/stage12_parity_cpp.log` / `data/stage12_parity_web.log`. Deploy: NOT RUN (belum ada persetujuan publikasi). |

## Perintah yang dijalankan (aktual)

1. `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp src/stack.cpp src/app.cpp src/main.cpp -o k02_app`  
   - Exit: 0 (PASS)
2. `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp src/stack.cpp src/app.cpp tests/stage10_test.cpp -o stage10_test`  
   - Exit: 0 setelah perbaikan warning `unused function` pada test (PASS)
3. `./stage10_test 2>&1 | tee data/stage10_test.log`  
   - Exit: 0, `SUMMARY checks=189 failures=0 -> PASS` (PASS)
4. `g++ -std=c++17 -Wall -Wextra -pedantic -fsanitize=address,undefined -Isrc ... tests/stage10_test.cpp -o stage10_test_asan`  
   - Exit: 0 (PASS)
5. `./stage10_test_asan 2>&1 | tee data/stage10_test_asan.log`  
   - Exit: 0, `SUMMARY checks=189 failures=0 -> PASS`, tanpa laporan ASan/UBSan (PASS)
6. Regresi (compile+run):  
   - stage04: `checks=80 failures=0 -> PASS`  
   - stage05: `checks=26 failures=0 -> PASS`  
   - stage06: `checks=49 failures=0 -> PASS`  
   - stage07: `checks=65 failures=0 -> PASS`  
   - stage08: `checks=75 failures=0 -> PASS` (butuh `src/stack.cpp` karena `app.cpp` kini memanggil stack)  
   - stage09: `checks=79 failures=0 -> PASS`
7. Smoke app: `printf '2\n3\n4\n5\n6\n7\n8\n11\n' | ./k02_app`  
   - Exit: 0, menampilkan pesan aman untuk list kosong/riwayat kosong (PASS)

## Hasil per area (aktual)

- **CRUD**: tambah/ubah/hapus by ID PASS; duplikat ID ditolak; ID tidak ditemukan ditolak; ID kosong ditolak.
- **Validasi/status**: `DATA_INCOMPLETE` untuk field kosong/tidak diketahui (bukan skor 0); `INVALID` untuk di luar rentang/tipe tidak valid; batas valid (daya 1/100000, durasi 0/24, frekuensi 0/1000, persen 0/100, hari 1/366) lulus.
- **M1/M2/S**: kontrol A/B/C menghasilkan M1=100/50/0; turunan M2 (potensi/gap/biaya) sesuai rumus; M2=42.5/42.6210826211/57.5; S=71.25/46.3105413105/28.75; formula `S=0.50*M1+0.50*M2` konsisten.
- **Aturan max==min**: nilai identik menghasilkan skor indikator/modul/akhir 50 dan catatan `max==min`.
- **Incomplete/invalid**: tidak masuk skor/ranking; ranking hanya VALID.
- **Sorting**: Selection Sort manual PASS; tie S/M1 identik -> ID numerik naik (2 sebelum 10); kasus kosong/1 elemen aman.
- **Searching**: Linear Search ID ditemukan/tidak ditemukan PASS; nama substring case-insensitive ("kulkas"/"KULKAS") menemukan 6 record; tidak ada hasil = kosong.
- **Pointer/linked list**: insert front/back/at, find, remove front/back/at/by id, traversal, head/tail/count benar; duplikat/indeks salah ditolak.
- **Stack LIFO**: push/pop/peek/overflow/snapshot/clear PASS; undo ADD/UPDATE/DELETE mengembalikan state; undo stack kosong ditolak.
- **Save/load**: round-trip 30 record identik seluruh field; load file rusak/field kurang/tidak ada ditolak secara transactional (data aktif tetap utuh); error tulis direktori tidak ada dilaporkan.
- **Dataset 30**: tepat 30 record, ID unik, semua VALID+SYNTHETIC+seed 42; rentang aktual daya 5-5000, durasi 1-24, frekuensi 1-6, target 5-41, realisasi 0-95; relasi turunan M2 konsisten; tie ID 23 sebelum 24 pada ranking.
- **Call stack**: trace ENTER/EXIT menunjukkan nesting `showRanking -> buildRanking -> selectionSortRanking`.
- **Menu**: input kosong/nonangka/di luar rentang ditolak; EOF keluar aman; operasi pada list kosong aman.

## Defect yang ditemukan & perbaikan

| ID | Gejala | Akar penyebab | Perbaikan | Status |
|---|---|---|---|---|
| D10-01 | Build test tahap 10 gagal karena warning `-Wunused-function` (dengan `-Wall -Wextra -pedantic`) | Fungsi helper `findNodeByTraversal` tidak dipakai | Fungsi helper dihapus dari `tests/stage10_test.cpp` | FIXED (build PASS) |
| D10-02 | 1 check gagal: "undo: stack kosong ditolak" | Kasus uji melakukan undo ADD lalu undo DELETE sehingga stack sudah kosong sebelum assertion terakhir | Skenario uji diperbaiki agar assertion "stack kosong" dilakukan setelah stack benar-benar kosong | FIXED (189/189 PASS) |

Tidak ada perubahan formula/bobot/rubrik. Tidak ada defect algoritma produksi yang ditemukan pada tahap ini.

## Catatan keterbatasan

- Web demo (`web/`) sudah ada; parity diuji pada fungsi murni (7 vektor) dan PASS, tetapi rendering
  DOM/browser tidak diuji otomatis dan deployment GitHub Pages: NOT RUN (menunggu persetujuan eksplisit).
- Pengujian dilakukan pada dataset sintetis 30 record (seed 42) dan skenario terkontrol/unit/integration; bukan bukti empiris domain energi.
- Regresi stage08 perlu menyertakan `src/stack.cpp` saat link karena `app.cpp` sekarang bergantung pada modul stack (perilaku aktual build).
- Binary test/build (`stage10_test`, `stage10_test_asan`, `k02_app`, dll.) adalah artefak lokal; tidak di-commit.
