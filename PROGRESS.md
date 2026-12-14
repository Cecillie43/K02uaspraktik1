# PROGRESS — K02 UAS Praktik 1

## Status umum
- Kelompok: K02 (Pemantauan dan Optimalisasi Konsumsi Energi)
- Model AI: Big Pickle via OpenCode (sesuai aturan)
- Tahap aktif: seluruh tahap 01-12 selesai; publikasi GitHub Pages menunggu persetujuan eksplisit
- Blocker: PUBLISH_BLOCKED — belum ada persetujuan eksplisit untuk push/publikasi; `WEB_DEMO_URL.txt` = NOT VERIFIED (deploy NOT RUN)

## Log tahap (01-12)

| Tahap | File prompt | Status | Ringkasan bukti |
|---|---|---|---|
| 01 | 01_analisis_spesifikasi.md | DONE | `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md` dibuat. Spesifikasi K02 disalin dari prompt; workbook eksternal tidak ditemukan di workspace. Tidak ada coding fitur. |
| 02 | 02_desain_ipo_flowchart.md | DONE | `docs/design.md` dibuat: IPO keseluruhan + M1/M2, pseudocode, `Candidate`/`Node`, pointer & linked list, stack, aturan ranking, 6 flowchart Mermaid (tervalidasi parser), kompleksitas. Tidak ada source code aplikasi. |
| 03 | 03_generator_30_data_cpp17.md | DONE | `tools/generate_data.cpp` (C++17, seed 42) menghasilkan tepat 30 record VALID di `data/dataset_synthetic.csv`; `docs/data_dictionary.md` dibuat. Kompilasi bersih, run PASS, reproducible (hash identik). |
| 04 | 04_pointer_linked_list_crud.md | DONE | `Candidate`, `Node`, singly linked list (head/tail/next/count), CRUD manual, CSV loader + validasi per baris. Uji 80/80 PASS; ASan/UBSan bersih. Dokumentasi pointer/alamat/traversal/kompleksitas. |
| 05 | 05_sort_search_callstack.md | DONE | Selection Sort manual (S desc, M1 desc, ID asc, swap seluruh record), Linear Search manual (ID + nama substring case-insensitive), call stack nyata showRanking->buildRanking->calculateScores/selectionSort. Uji 26/26 PASS. |
| 06 | 06_implementasi_m1.md | DONE | M1 K02 (daya 35% COST, durasi 40% COST, frekuensi 25% COST) diimplementasikan per fungsi indikator + agregasi; max==min=50; DATA_INCOMPLETE/INVALID tidak diskor. Unit test 49/49 PASS. |
| 07 | 07_implementasi_m2.md | DONE | M2 K02 (potensi 40% BENEFIT, gap target 35% COST, biaya 25% COST) diimplementasikan: turunan terpisah, konversi per indikator, agregasi, max==min=50, DATA_INCOMPLETE/INVALID dilewati. Unit test 65/65 PASS + regresi 05/06 PASS. |
| 08 | 08_integrasi_menu_ranking.md | DONE | `src/app.*`, `src/main.cpp`, `tests/stage08_test.cpp`: menu 11 opsi, CRUD, M1/M2/S=0.50M1+0.50M2, ranking VALID saja, searching, input aman. Uji 75/75 PASS; regresi 04-07 PASS; ASan/UBSan bersih. |
| 09 | 09_stack_filehandling.md | DONE | `src/stack.*` Stack LIFO manual berkapasitas tetap + overflow; undo ADD/UPDATE/DELETE di menu; CSV escaping/kuot; load transactional menolak baris rusak tanpa mengubah data aktif. Uji 79/79 PASS; regresi 04-08 PASS; ASan/UBSan bersih. |
| 10 | 10_pengujian.md | DONE | `docs/test_plan.md`, `docs/test_report.md`, `tests/stage10_test.cpp`, log build/test. Clean build PASS; stage10 `checks=189 failures=0` PASS; ASan/UBSan PASS; regresi 04-09 PASS. Web parity: saat tahap 10 NOT RUN (web belum ada); kini PASS 7/7 di tahap 12. |
| 11 | 11_validasi_sensitivitas.md | DONE | `tests/stage11_test.cpp` (validator C++17 + rekalkulasi independen + statistik + sensitivitas), `docs/validation_report.md`, `docs/validation_sensitivity.md`, log validasi normal & ASan. `checks=45 failures=0` PASS; M1/M2/S manual mismatch=0; sensitivitas 6 skenario, Spearman 0.9123–0.9720; bobot baseline tidak diubah. |
| 12 | 12_dokumentasi_demo_audit.md | DONE | `README.md`, `docs/technical_report.md`, `docs/demo_guide.md`, `docs/rps_mapping.md`, `docs/final_audit.md`, `TEST_PARITY.md`, `WEB_DEMO_URL.txt`, demo web `web/` (index/style/app). Build final + semua test PASS (stage04-11 80/26/49/65/75/79/189/45, failures=0; smoke PASS; ASan PASS; parity 7/7 identik). Audit: STL terlarang NONE, secret/data pribadi NONE. Deploy/Pages: NOT RUN, PUBLISH_BLOCKED (menunggu persetujuan). |

## Detail tahap 01
- Tanggal: 2026-12-14
- File dibuat/diubah: `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md`
- Sumber diperiksa: `00_README.md`, `01_analisis_spesifikasi.md`, daftar file workspace `/workspaces/K02uaspraktik1`, pencarian dokumen workbook/pembagian di `/workspaces`.
- Temuan: dokumen pembagian kelompok/workbook data dictionary eksternal tidak ditemukan di workspace; spesifikasi K02 diambil dari `01_analisis_spesifikasi.md`.
- Perintah/bukti:
  - `ls -la` (PASS) — melihat isi workspace.
  - `find /workspaces -maxdepth 3 -type f (...)` (PASS) — memastikan tidak ada workbook/data dictionary.
  - Pembuatan file via redirection (PASS).
- Hasil: PASS (dokumen tahap 01 lengkap).
- Verifikasi ulang sesi ini:
  - Cek 12 bagian wajib `PROJECT_SPEC.md` (Masalah, Tujuan, Aktor, Ruang lingkup, Fungsional, Nonfungsional, IPO, Status data, Risiko, Batasan, Acceptance, Pemetaan 6 materi) -> PASS (12/12).
  - Cek bobot indikator tidak berubah (M1 35/40/25, M2 40/35/25) -> PASS.
  - Cek `PROGRESS.md` memuat 12 baris tahap -> PASS.
  - Cek tidak ada file source C++ (`*.cpp/*.hpp/*.h`) -> PASS (0 file; sesuai larangan coding fitur tahap ini).
  - Cek workbook/data dictionary eksternal di `/workspaces` -> tidak ditemukan (0 hasil); spesifikasi K02 bersumber dari `01_analisis_spesifikasi.md`.
- Belum selesai: tahap 02-12; belum ada source C++/build/test (memang belum diminta).

## Detail tahap 02
- Tanggal: 2026-12-14
- File dibuat: `docs/design.md`. File diubah: `PROGRESS.md`.
- Isi desain: IPO keseluruhan & per modul M1/M2, menu, validasi/status data, error handling, pseudocode (normalisasi, validasi, hitung skor, Selection Sort, Linear Search, Stack, simpan/muat, call stack), struktur `Candidate` & `Node`, pointer/linked list, aturan ranking, 6 flowchart Mermaid, analisis kompleksitas.
- Perintah/bukti:
  - Cek kelengkapan item desain (`grep` IPO/M1/M2/Candidate/Node/ranking/kompleksitas) -> PASS (13/13).
  - Cek jumlah blok Mermaid = 6; parsing tiap blok dengan parser Mermaid asli (`mermaid.parse` via Node + jsdom di `/tmp/opencode/mmcheck`) -> PASS (6/6, fail=0).
  - Cek tidak ada source C++ (`*.cpp/*.hpp/*.h`) -> PASS (0 file).
- Hasil: PASS (dokumen desain lengkap, flowchart valid).
- Catatan: renderer Mermaid CLI/puppeteer tidak dipasang (hindari unduhan Chromium besar); validasi memakai parser Mermaid, bukan render gambar.
- Belum selesai: tahap 03-12; belum ada implementasi/build/test aplikasi (belum diminta).

## Detail tahap 03
- Tanggal: 2026-12-14
- File dibuat: `tools/generate_data.cpp`, `data/dataset_synthetic.csv`, `docs/data_dictionary.md`, `data/generation.log`. File diubah: `PROGRESS.md`.
- Generator: C++17 (`<random>`, `<vector>`, `<fstream>`, `<iomanip>`, `<string>`, plus `<filesystem>`/`<cmath>`), seed default 42 (argumen seed opsional), 30 record, 10 kategori peralatan, variabel laten skenario (intensitas, efisiensi, disiplin hemat) sehingga kolom saling berkorelasi.
- Edge case disisipkan: ID 23/24 identik (uji tie-break), ID 26 durasi 24 jam, ID 27 realisasi 0%, ID 28 realisasi 95%, ID 29 high-load 5000 W, ID 30 peralatan kecil 5 W. Dataset utama tetap 30 record VALID.
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data` -> PASS (`compile_exit: 0`, tanpa warning).
  - `./generate_data` -> PASS (`Generated 30 synthetic records`, `VALIDATION: PASS`, `run_exit: 0`).
  - `wc -l data/dataset_synthetic.csv` -> 31 baris (1 header + 30 data).
  - Validasi independen Node (`/tmp/opencode/validate_dataset.mjs`): `rows=30 unique_ids=30 fields=12`, semua `status=VALID`, `data_origin=SYNTHETIC`, `seed=42` -> PASS.
  - Reproduksibilitas: jalankan generator dua kali seed 42 -> SHA-256 identik.
  - Rentang aktual: daya 5–5000 W, durasi 1–24 jam, frekuensi 1–6 kali/hari, target 5–41%, realisasi 0–95%.
- Hasil: PASS.
- Catatan: `generate_data` adalah binary build artifact (tidak di-commit); data hanya diringkas, tidak dicetak penuh ke terminal.
- Belum selesai: tahap 04-12; belum ada aplikasi C++ utama/build/test aplikasi (belum diminta).

## Detail tahap 04
- Tanggal: 2026-12-14
- File dibuat: `src/candidate.h`, `src/candidate.cpp`, `src/linked_list.h`, `src/linked_list.cpp`, `src/csv_loader.h`, `src/csv_loader.cpp`, `tests/stage04_test.cpp`, `tests/fixtures/csv_with_bad_rows.csv`, `docs/pointer_linked_list.md`, `data/stage04_test.log`, `data/stage04_test_asan.log`. File diubah: `PROGRESS.md`.
- Implementasi: `Candidate` (field K02 + status/alasan + sentinil NaN/-1), `Node { Candidate data; Node* next; }`, `LinkedList` manual dengan `head_`, `tail_`, `next`, `count_`; operasi insert front/back/at, traverse (`forEach`/`displayTo`), find/update by id, delete front/back/at/by id, count, clear, destructor; copy/move dinonaktifkan agar tidak double free.
- CSV loader: validasi header 12 kolom, validasi tiap baris; baris parse gagal/kolom kurang/id kosong/tidak dikenal dilaporkan dengan nomor baris dan tidak dimasukkan (tidak ada record parsial); nilai kosong -> NaN/-1 lalu `DATA_INCOMPLETE`; di luar rentang -> `INVALID`; duplikat id ditolak. Dataset utama dimuat 30 `VALID`.
- Skenario uji: list kosong, satu node, banyak node, duplikat ID, ID tidak ditemukan, hapus awal/tengah/akhir, delete semua posisi, traversal/alamat pointer, tampil, validasi status, muat CSV utama, muat CSV rusak (baris 3/4/5 error; baris 6 INVALID; baris 7 DATA_INCOMPLETE).
- Perintah/bukti:
  - Compile normal `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp tests/stage04_test.cpp -o stage04_test` -> PASS (exit 0, tanpa warning).
  - Run `./stage04_test` -> PASS: `SUMMARY checks=80 failures=0 -> PASS`, exit 0.
  - Compile+run sanitizer `-fsanitize=address,undefined` -> PASS, exit 0, tanpa laporan leak/UB.
  - Load `data/dataset_synthetic.csv` -> `loaded=30`, `skipped=0`, 30 node, semua `VALID`.
- Hasil: PASS (80/80 check + sanitizer bersih).
- Catatan: `stage04_test` dan `stage04_test_asan` adalah binary build artifact (tidak di-commit). Belum ada menu aplikasi/ranking/skor (tahap berikutnya).
- Belum selesai: tahap 08-12 (menu/ranking, stack+file, pengujian, sensitivitas, dokumentasi demo).

## Aturan bukti
- Gunakan label `PASS`, `FAIL`, atau `NOT RUN` untuk setiap test/perintah penting.
- Jangan klaim build/test berhasil jika belum dijalankan.

## Detail tahap 05
- Tanggal: 2026-12-14
- File dibuat: `src/scoring.h`, `src/scoring.cpp`, `src/algorithms.h`, `src/algorithms.cpp`, `tests/stage05_test.cpp`, `docs/algorithm_notes.md`, `data/stage05_test.log`. File diubah: `src/candidate.h` (field turunan/skor), `src/candidate.cpp` (catatan validasi), `PROGRESS.md`.
- Implementasi:
  - Selection Sort manual (`selectionSortRanking`) pada `std::vector<RankedEntry>`; swap seluruh record; tie-break: `skorAkhir` desc, `M1` desc, `ID` asc (numeric-aware). Tanpa `std::sort`.
  - Linear Search manual: `linearSearchById` (pointer node/nullptr) dan `linearSearchByName` (substring case-insensitive, semua kecocokan). Tanpa `std::find`.
  - Call stack nyata: `showRanking() -> buildRanking() -> calculateScores()` dan `-> selectionSortRanking()`; `CallTrace` merekam ENTER/EXIT (bukti nesting, bukan pengganti call stack mesin).
  - Scoring: min-max record VALID saja; BENEFIT/COST; `max==min` => skor 50 + catatan; M1=0.35*daya+0.40*durasi+0.25*frekuensi; M2=0.40*potensi+0.35*gap+0.25*biaya; S=0.50*M1+0.50*M2; presisi internal `double`.
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp tests/stage05_test.cpp -o stage05_test` -> PASS (exit 0; warning unused function diperbaiki, build ulang bersih).
  - `./stage05_test | tee data/stage05_test.log` -> PASS, `SUMMARY checks=26 failures=0 -> PASS`, exit 0.
  - Cek larangan: `grep` `std::sort|std::find|std::list|std::stack|<algorithm>` di `src/`+test tahap 05 -> PASS (tidak ditemukan).
  - Regresi tahap 04: compile+run `tests/stage04_test.cpp` -> PASS (`SUMMARY checks=80 failures=0 -> PASS`).
- Hasil uji penting: sort kosong/1 elemen/terbalik/seri PASS; tie 23/24 (S & M1 sama) => ID 23 sebelum 24 (pos23=12,pos24=13); search ID ditemukan/tidak ditemukan PASS; search nama "kulkas" ditemukan, nama tidak ada kosong; call trace urutan ENTER/EXIT sesuai nested call.
- Belum selesai: tahap 08-12 (integrasi menu/ranking penuh, stack undo+file, pengujian, sensitivitas, dokumentasi demo).

## Detail tahap 06
- Tanggal: 2026-12-14
- File dibuat: `docs/m1_method.md`, `tests/stage06_test.cpp`, `data/stage06_test.log`. File diubah: `src/scoring.h`, `src/scoring.cpp`, `PROGRESS.md`.
- Implementasi M1 (K02, sesuai spesifikasi):
  - Fungsi konversi terpisah: `scoreDayaWatt` (COST,35%), `scoreDurasiJamPerHari` (COST,40%), `scoreFrekuensiKaliPerHari` (COST,25%); juga `scoreBenefit/scoreCost/scoreUrgency` generik.
  - Normalisasi min-max pada record VALID; `max==min` => skor 50 + catatan.
  - Agregasi `aggregateM1 = 0.35*daya + 0.40*durasi + 0.25*frekuensi` (bobot total 100%), presisi internal `double`.
  - `calculateM1` memvalidasi status; `DATA_INCOMPLETE`/`INVALID` dilewati (tidak diskor/ranking). `calculateScores` memakai fungsi M1 yang sama.
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp tests/stage06_test.cpp -o stage06_test` -> PASS (exit 0).
  - `./stage06_test | tee data/stage06_test.log` -> PASS, `SUMMARY checks=49 failures=0 -> PASS`, exit 0.
  - Regresi tahap 05: compile+run `tests/stage05_test.cpp` -> PASS (`SUMMARY checks=26 failures=0 -> PASS`).
- Bukti hitung manual: contoh (80,60,40)=62.0; dataset kecil A=100,B=0,C=50; dataset aktual ID30 (daya min,durasi min,frek=2 dari min1/max6) => M1=95.0; ID26 durasi 24 => skor durasi 0; ID29 daya 5000 => skor daya 0.
- Belum selesai: tahap 08-12 (menu/ranking, stack+file, pengujian, sensitivitas, dokumentasi demo).

## Detail tahap 07
- Tanggal: 2026-12-14
- File dibuat: `docs/m2_method.md`, `tests/stage07_test.cpp`, `data/stage07_test.log`. File diubah: `src/scoring.h`, `src/scoring.cpp`, `PROGRESS.md`.
- Implementasi M2 (K02, sesuai spesifikasi, bobot 40/35/25):
  - Turunan terpisah: `computeBaselineKwh` (W/1000*jam*hari), `computeEnergiSetelahKwh` (baseline*(1-realisasi/100)), `computePotensiPenghematanKwh` (max(0, baseline-setelah), BENEFIT), `computeKesenjanganTargetPersen` (abs(target-realisasi), % poin, COST), `computeBiayaEnergiRp` (setelah*tarif, COST). Tarif/periode parameter simulasi eksplisit.
  - Konversi per indikator: `scorePotensiPenghematanKwh`, `scoreKesenjanganTargetPersen`, `scoreBiayaEnergiRp`; max==min => 50.
  - Agregasi `aggregateM2 = 0.40*potensi + 0.35*gap + 0.25*biaya` (total 100%), presisi internal double.
  - `calculateM2` + `calculateScores` konsisten; DATA_INCOMPLETE/INVALID dilewati (tidak diskor 0).
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp tests/stage07_test.cpp -o stage07_test` -> PASS (exit 0).
  - `./stage07_test | tee data/stage07_test.log` -> PASS, `SUMMARY checks=65 failures=0 -> PASS`.
  - Regresi tahap 05: compile+run -> PASS (`checks=26 failures=0`). Regresi tahap 06: PASS (`checks=49 failures=0`).
- Bukti manual: dataset kecil A=100,B=0,C=50; ID28 aktual (70.3W,13.08h,real 95%,target 17.4%) => baseline 27.58572 kWh, potensi 26.206434, gap 77.6 pp, biaya 2068.929; ID27 realisasi 0% potensi 0; ID29 biaya besar.
- Belum selesai: tahap 08-12.

## Detail tahap 08
- Tanggal: 2026-12-14
- File dibuat: `src/app.h`, `src/app.cpp`, `src/main.cpp`, `tests/stage08_test.cpp`, `data/stage08_test.log`, `data/stage08_test_asan.log`, `data/stage08_menu_smoke.log`. File diubah: `PROGRESS.md`.
- Integrasi:
  - `AppState` membungkus linked list, parameter skor, path dataset/simpan, riwayat aktivitas, dan flag skor.
  - Menu console 11 opsi: tambah, tampil, ubah, hapus, hitung skor, ranking, cari, riwayat, simpan CSV, muat CSV, keluar; `main.cpp` memanggil `runMenu(std::cin, std::cout, state)`.
  - CRUD memakai linked list manual (insert/update/remove by ID) dan validasi status per record.
  - Hitung skor memakai `calculateScores`; ranking memakai `showRanking -> buildRanking -> calculateScores/selectionSortRanking` (call stack bertingkat); formula `S = 0.50*M1 + 0.50*M2` diverifikasi per record.
  - Hanya `VALID` yang diskor dan masuk ranking; `DATA_INCOMPLETE`/`INVALID` dicetak beserta alasan tidak masuk ranking.
  - Searching manual: `linearSearchById` dan `linearSearchByName` (substring case-insensitive).
  - Validasi input: menu nonangka/kosong/di luar rentang ditolak tanpa loop tak berujung; EOF keluar aman; field angka nonangka ditolak; string wajib tidak boleh kosong; operasi pada list kosong ditangani; ID duplikat ditolak.
  - Simpan/muat CSV dasar memakai header 12 kolom yang sama dengan loader; muat bersifat transactional terhadap kegagalan fatal (data aktif tetap utuh bila gagal). Pendalaman Stack manual dan aturan file penuh tetap untuk tahap 09.
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp src/app.cpp tests/stage08_test.cpp -o stage08_test` -> PASS (exit 0, tanpa warning).
  - `./stage08_test | tee data/stage08_test.log` -> PASS, `SUMMARY checks=75 failures=0 -> PASS`.
  - Compile+run `-fsanitize=address,undefined` -> PASS (exit 0; `SUMMARY checks=75 failures=0`, tanpa laporan leak/UB).
  - Build aplikasi: `g++ ... src/main.cpp -o k02_app` -> PASS; smoke test `printf '10\n\n5\n6\n11\n' | ./k02_app` -> PASS (`VALID=30`, ranking tampil, exit 0).
  - Regresi: stage04 `checks=80` PASS; stage05 `checks=26` PASS; stage06 `checks=49` PASS; stage07 `checks=65` PASS.
  - Cek larangan `std::sort|std::find|std::list|std::stack|<algorithm>|<list>|<stack>` di `src/` + test tahap 08 -> tidak ditemukan (PASS).
- Hasil: PASS (75/75 check; sanitizer bersih; regresi tahap 04-07 PASS; aplikasi dapat dijalankan).
- Catatan: `stage08_test`, `stage08_test_asan`, `k02_app` adalah build artifact (tidak di-commit). Save/load di tahap ini masih versi dasar; Stack manual, undo LIFO, dan file handling menyeluruh dikerjakan pada tahap 09.
- Belum selesai: tahap 09-12 (Stack manual + file handling penuh, pengujian formal, sensitivitas, dokumentasi demo web).

## Detail tahap 09
- Tanggal: 2026-12-14
- File dibuat: `src/stack.h`, `src/stack.cpp`, `tests/stage09_test.cpp`, `docs/stack_filehandling.md`, `data/stage09_test.log`, `data/stage09_test_asan.log`, `data/stage09_menu_smoke.log`. File diubah: `src/csv_loader.cpp`, `src/app.h`, `src/app.cpp`, `PROGRESS.md`.
- Implementasi:
  - Stack LIFO manual `k02::ActionStack` berbasis node dengan pointer `top_`; operasi `push`, `pop`, `peek`, `isEmpty`, `size`, `capacity`, `clear`, `snapshotTopDown`; kapasitas tetap (default 100) dan `push` mengembalikan `false` saat overflow. Tanpa kontainer stack/list STL.
  - `ActionRecord` menyimpan tipe `ADD/UPDATE/DELETE`, deskripsi, id, dan salinan `Candidate before`. Undo: ADD menghapus record; UPDATE memulihkan `before`; DELETE menambahkan kembali `before`; sifat LIFO nyata.
  - Menu opsi 8 menjadi "Riwayat aksi (Stack LIFO) + Undo": menampilkan isi stack terbaru-dulu, kedalaman/kapasitas, konfirmasi `y/n`; stack kosong tidak meminta input.
  - CSV: penulisan memakai escaping (`csvEscape`) untuk koma/kuot/baris baru dengan penggandaan kuot; parser loader mendukung field berkuot dan mendeteksi kuot tidak tertutup. Presisi `double` memakai `max_digits10` agar round-trip identik.
  - Load transactional: memuat ke `LinkedList temporary`; data aktif hanya diganti bila tidak fatal, `skipped == 0`, dan minimal 1 record dimuat. File kosong/header rusak/field kurang/ID duplikat/kuot rusak/file tidak ada -> load ditolak dan data aktif tetap utuh. Setelah load berhasil, stack undo dibersihkan.
  - Error tulis (direktori tidak ada/stream gagal) dilaporkan dengan pesan jelas.
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp src/stack.cpp src/app.cpp tests/stage09_test.cpp -o stage09_test` -> PASS (exit 0, tanpa warning).
  - `./stage09_test | tee data/stage09_test.log` -> PASS, `SUMMARY checks=79 failures=0 -> PASS`.
  - Compile+run `-fsanitize=address,undefined` -> PASS (exit 0; `SUMMARY checks=79 failures=0`, tanpa leak/UB).
  - Round-trip 30 record: seluruh field (id, nama, daya, durasi, frekuensi, target, realisasi, hari, tarif, status, data_origin, seed) identik -> PASS.
  - Escaping nama berisi koma dan kuot round-trip -> PASS. Load file kosong/header rusak/field kurang/ID duplikat/kuot rusak/file tidak ada/fixture rusak semuanya ditolak dengan data aktif utuh -> PASS.
  - Regresi: stage04 `checks=80`; stage05 `checks=26`; stage06 `checks=49`; stage07 `checks=65`; stage08 `checks=75` -> semua PASS.
  - Larangan `std::sort|std::find|std::list|std::stack|<algorithm>|<list>|<stack>` di `src/` + test tahap 09 -> tidak ditemukan (PASS).
  - Smoke menu: `printf '10\n\n1\n900\nUji Undo\n100\n2\n1\n20\n10\n30\n1500\n42\n8\ny\n9\n...\n10\n...\n5\n6\n11\n' | ./k02_app` -> PASS; undo ADD 900 berhasil, simpan 30 record, muat ulang 30 record, skor/ranking tampil, exit 0.
- Hasil: PASS (79/79 check; sanitizer bersih; regresi 04-08 PASS; menu undo/save/load berjalan).
- Catatan: `stage09_test`, `stage09_test_asan`, `k02_app` adalah build artifact (tidak di-commit). Undo DELETE menempatkan record kembali di akhir list (urutan posisi asli tidak dijamin).
- Belum selesai: tahap 10-12 (pengujian formal, validasi/sensitivitas, dokumentasi + demo web/audit).

## Detail tahap 11
- Tanggal: 2026-12-14
- File dibuat: `tests/stage11_test.cpp`, `docs/validation_sensitivity.md`, `docs/validation_report.md`, `data/stage11_validation.log`, `data/stage11_validation_asan.log`. File diubah: `PROGRESS.md`.
- Lingkup validator (`tests/stage11_test.cpp`, C++17):
  - Membaca CSV mentah terpisah dari loader: header 12 kolom, tepat 30 record, 12 kolom/tipe angka, ID positif & unik, rentang proyek, status enum, `data_origin=SYNTHETIC`/seed 42, 10 kategori, format `<Kategori> Zona-NN` cocok ID.
  - Konsistensi turunan M2: baseline, energi setelah, potensi (clamp >=0), gap absolut, biaya; dibandingkan dengan field hasil aplikasi.
  - Rekalkulasi independen M1/M2/S dengan formula manual terpisah (min–maks dihitung ulang dari 30 VALID) lalu dibandingkan dengan `calculateScores`/`showRanking`.
  - Statistik deskriptif (min, max, mean, median) untuk 6 variabel input + M1/M2/S; frekuensi 10 kategori.
  - Korelasi Pearson (target–realisasi, daya–baseline, durasi–frekuensi, target–load proxy) ditandai karakteristik sintetis.
  - Uji normalisasi `max==min` (skor 50), pembagian nol, `INVALID`/`DATA_INCOMPLETE` tidak diskor, ranking hanya VALID, outlier IQR, konsistensi satuan (biaya = kWh_setelah × tarif; frekuensi tidak dikalikan ganda).
  - Sensitivitas WHAT-IF 6 skenario (BASELINE, EQUAL_INTERNAL, POWER_AND_SAVINGS, DURATION_AND_GAP, MODULE_M1_70, MODULE_M2_70) tanpa mengubah bobot baseline; hitung ulang agregasi, Selection Sort lokal, Spearman, posisi berubah, delta maks, perubahan top-5.
- Perintah/bukti:
  - `g++ -std=c++17 -Wall -Wextra -pedantic -Isrc src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp tests/stage11_test.cpp -o stage11_test` -> PASS (exit 0, tanpa warning).
  - `./stage11_test > data/stage11_validation.log 2>&1` -> PASS, `SUMMARY checks=45 failures=0 -> PASS`, exit 0.
  - Compile+run `-fsanitize=address,undefined` -> PASS, `SUMMARY checks=45 failures=0`, tanpa leak/UB.
  - Cek larangan `std::sort|std::find|std::list|std::stack|std::max|<algorithm>|<list>|<stack>` di `tests/stage11_test.cpp` -> tidak ditemukan.
  - Regresi `./stage10_test` -> PASS (`checks=189 failures=0`).
- Hasil aktual:
  - Struktur/tipe/rentang/kategori/status: seluruhnya PASS; loader aplikasi `loaded=30 skipped=0`.
  - Turunan M2: 30/30 diperiksa, mismatch=0.
  - Rekalkulasi independen M1/M2/S: 30/30 cocok, mismatch=0, selisih maksimum `0.000000000000`.
  - Statistik: M1 mean 82.4978 (min 24.3478, max 95.8284); M2 mean 57.4200 (min 29.6347, max 67.2202); S mean 69.9589 (min 44.0360, max 77.5007).
  - Korelasi: target–realisasi 0.0125 (sangat lemah, positif), daya–baseline 0.9772, durasi–frekuensi -0.0868, target–load proxy 0.3556. Dicatat sebagai karakteristik sintetis, bukan bukti kausal.
  - Outlier daya IQR: Q1=83.3, Q3=409.3, IQR=326.0, terdeteksi ID 29 (5000 W, disengaja).
  - Sensitivitas: ranking BASELINE identik aplikasi; Spearman 0.9123–0.9720; ID 30 selalu peringkat 1; MODULE_M2_70 paling sensitif (delta maks 8; ID 23/24 masuk top-5, ID 9/10 keluar). Bobot baseline tidak diubah.
- Hasil: PASS (45/45 check; sanitizer bersih).
- Catatan: `stage11_test` dan `stage11_test_asan` adalah build artifact (tidak di-commit). File `docs/validation_report.md` dibuat untuk memenuhi tugas validator/statistik; `docs/validation_sensitivity.md` memuat detail lengkap termasuk sensitivitas.
- Ditindaklanjuti: tahap 12 selesai (dokumentasi, demo web, parity, audit); publikasi GitHub Pages masih menunggu persetujuan eksplisit.

## Detail tahap 12
- Tanggal: 2026-12-14
- File dibuat/diubah:
  - `README.md` — dokumentasi utama: fitur, build/run, menu, dataset, formula, struktur, RPS, web demo, bukti uji, troubleshooting, keamanan/publikasi.
  - `docs/technical_report.md` — laporan teknis: masalah/kebutuhan, IPO, struktur data, formula, generator, 6 materi, implementasi, hasil uji, validasi, keterbatasan.
  - `docs/demo_guide.md` — skenario demo UAS 8–12 menit dengan urutan menu/input aktual.
  - `docs/rps_mapping.md` — pemetaan 6 materi RPS ke file/fungsi dan bukti uji.
  - `docs/final_audit.md` — bukti audit build/test, STL terlarang, secret/data pribadi, free-tier, status publikasi.
  - `TEST_PARITY.md` — 7 vektor parity (5 skor + 2 status) dengan nilai aktual.
  - `WEB_DEMO_URL.txt` — `NOT VERIFIED`, deploy `NOT RUN`, alasan belum publikasi; tanpa URL palsu.
  - `web/index.html`, `web/style.css`, `web/app.js` — demo web statis (dataset tertanam, validasi, M1/M2/S, Selection Sort manual, search, tambah record); tanpa CDN/network/backend.
  - `tests/stage12_parity.cpp`, `tools/parity_check.mjs` — pembangkit output parity C++ dan web.
  - `docs/test_report.md` — baris web parity diubah menjadi PASS 7/7 vektor; catatan deploy NOT RUN.
  - `PROGRESS.md` — status umum, baris tahap 12, dan detail ini.
- Perintah/bukti:
  - Build final semua target: `data/stage12_final_build.log` -> seluruh exit 0 tanpa warning.
  - Test final: `data/stage12_final_tests.log` -> stage04 80/0, 05 26/0, 06 49/0, 07 65/0, 08 75/0, 09 79/0, 10 189/0, 11 45/0, semua PASS; parity_cpp/web/diff exit 0; smoke exit 0; stage10_asan 189/0; stage11_asan 45/0.
  - Smoke: `printf '10\n\n5\n6\n7\n1\n17\n8\n11\n' | ./k02_app` -> exit 0, `data/stage12_smoke.log`.
  - Parity: `./stage12_parity > data/stage12_parity_cpp.log`; `node tools/parity_check.mjs > data/stage12_parity_web.log`; `diff` -> identik.
  - Audit: `data/stage12_audit.log` -> STL terlarang NONE, web network/sort NONE, secret-like NONE, email/phone NONE; file `.env`/key/credentials tidak ada.
- Hasil aktual:
  - Vektor parity identik: ID 1 `84.464142/57.735735/71.099939`; ID 17 `58.670070/67.220177/62.945124`; ID 23 `82.266127/64.139112/73.202619`; ID 29 `24.347826/63.724227/44.036026`; ID 30 `95.000000/60.001333/77.500667`; status `DATA_INCOMPLETE` dan `INVALID` sama.
  - Binary tracked yang sempat berubah karena rebuild (stage04-07) dikembalikan ke HEAD agar tidak ada perubahan binary tak disengaja; build final tetap tercatat di log.
- Hasil: PASS untuk dokumentasi/audit/parity/test; deploy web NOT RUN.
- Status publikasi: PUBLISH_BLOCKED — belum ada persetujuan eksplisit; tidak ada `git push`, perubahan visibility, atau aktivasi GitHub Pages.
- Belum selesai: publikasi GitHub Pages/URL demo aktif (menunggu persetujuan eksplisit mahasiswa).
- Verifikasi ulang setelah dokumentasi dibuat: `node tools/parity_check.mjs` vs `./stage12_parity` -> identik; smoke `10→6→11` -> exit 0.
