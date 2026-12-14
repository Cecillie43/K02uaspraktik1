# Pemetaan Enam Materi RPS — K02

Semua materi diimplementasikan pada source C++17 utama (bukan hanya demo web).
Bukti uji mengacu pada test/log yang benar-benar dijalankan.

| # | Materi RPS | File / fungsi utama | Wujud nyata | Bukti uji |
|---:|---|---|---|---|
| 1 | **Sorting manual (Selection Sort)** | `src/algorithms.cpp`: `lebihPrioritas`, `selectionSortRanking`; dipanggil `buildRanking` | Mengurutkan `std::vector<RankedEntry>` record `VALID`; swap seluruh record; tanpa `std::sort`. Tie-break: `S` desc → `M1` desc → ID numerik asc. | `stage05_test` (kasus kosong/1 elemen/terbalik/seri/tie ID 23–24), `stage10_test` (ranking), `stage11_test` (ranking baseline identik aplikasi) |
| 2 | **Searching manual (Linear Search)** | `src/algorithms.cpp`: `linearSearchById`, `linearSearchByName`; dipakai `handleSearch` di `src/app.cpp` | Traversal linked list manual; ID tepat; nama substring case-insensitive; tanpa `std::find`. | `stage05_test` (ID ditemukan/tidak, nama “kulkas”, tanpa hasil), `stage08_test`/`stage10_test` (search via app) |
| 3 | **Pointer** | `src/linked_list.h`: `struct Node { Candidate data; Node* next; }`, `head_`, `tail_`; `src/linked_list.cpp`; `src/candidate.*` | Navigasi node via `next`, insert/remove mengubah pointer, traversal `head→…`, salinan record saat sorting. | `stage04_test` (traversal/alamat pointer/CRUD), ASan/UBSan stage 04/10/11 bersih |
| 4 | **Linked List manual** | `src/linked_list.*`: `LinkedList` (insert front/back/at, find/update/remove by ID, count, clear, destructor) | Struktur data utama 30 record in-memory; CRUD menu memakai linked list (bukan `std::list`). | `stage04_test` (80 check), `stage09_test` (round-trip 30 record), `stage10_test` (integrasi menu) |
| 5 | **Stack LIFO manual** | `src/stack.h`, `src/stack.cpp`: `ActionStack`, `ActionRecord`; undo di `src/app.cpp` | Stack berbasis pointer `top_`, kapasitas tetap + overflow; menyimpan `before` untuk undo ADD/UPDATE/DELETE; tanpa `std::stack`. | `stage09_test` (push/pop/peek/overflow/snapshot/clear, undo LIFO), `stage10_test`, ASan/UBSan bersih |
| 6 | **Call Stack (fungsi bertingkat)** | `src/algorithms.cpp`: `showRanking` → `buildRanking` → `calculateScores`/`selectionSortRanking`; `CallTrace` ENTER/EXIT | Rantai pemanggilan nyata saat menu `6` (ranking); trace mencatat masuk/keluar fungsi. | `stage05_test` (urutan ENTER/EXIT/nesting), `stage10_test` (alur ranking), demo menu `6` |

## Catatan integrasi

- Menu aplikasi: `1` tambah, `2` tampil, `3` ubah, `4` hapus, `5` hitung skor, `6` ranking,
  `7` cari, `8` riwayat/undo, `9` simpan, `10` muat, `11` keluar.
- Formula M1/M2/S dan normalisasi berada di `src/scoring.cpp`; record
  `DATA_INCOMPLETE`/`INVALID` tidak diskor dan tidak masuk ranking.
- Larangan STL pengganti sudah diaudit: tidak ada `std::sort`, `std::find`, `std::list`,
  `std::stack`, `<algorithm>`, `<list>`, atau `<stack>` di `src/` dan `tests/`
  (lihat `docs/final_audit.md`).
- Demo web (`web/app.js`) memakai Selection Sort manual dan pencarian manual di JavaScript
  untuk parity formula/status; ini pelengkap, bukan pengganti implementasi C++17.
