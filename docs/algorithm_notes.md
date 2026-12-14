# Catatan Algoritma — Tahap 05 (K02)

Dokumen ini mendeskripsikan implementasi tahap 05 untuk kasus **K02 Pemantauan dan Optimalisasi Konsumsi Energi** (C++17, console). Fokus: **Selection Sort manual**, **Linear Search manual**, dan **Call Stack** fungsi bertingkat nyata.

Rujukan kode:
- `src/algorithms.h` — deklarasi sort/search/trace/ranking.
- `src/algorithms.cpp` — implementasi Selection Sort, Linear Search, call stack trace, `showRanking/buildRanking`.
- `src/scoring.h`, `src/scoring.cpp` — hitung skor M1/M2/S (dipanggil oleh `buildRanking()`).
- `src/candidate.h` — field skor/turunan pada `Candidate`.
- `tests/stage05_test.cpp` — uji tahap 05 (PASS 26/26).

Kendala kepatuhan (dicek): tidak ada `std::sort`, `std::find`, `std::list`, `std::stack` pada source tahap ini (`grep` tidak menemukan pemakaian).

## 1. Selection Sort manual (ranking)

### 1.1 Tujuan
Mengurutkan record **VALID** untuk ranking prioritas energi berdasarkan skor akhir.

### 1.2 Kunci urut / tie-break (sesuai instruksi tahap 05)
1. `skorAkhir` (S) **menurun** (descending).
2. Jika sama: `M1` **menurun**.
3. Jika masih sama: `ID` **menaik** (ascending, numeric-aware untuk ID numerik).

Comparator: `lebihPrioritas()` (`src/algorithms.cpp`).

### 1.3 Struktur data yang diurutkan
`buildRanking()` menyalin seluruh `Candidate` yang `status == VALID` ke `std::vector<RankedEntry>` (`RankedEntry{ Candidate candidate; }`). Selection Sort menukar **seluruh elemen `RankedEntry`** (swap object), sehingga seluruh field record ikut berpindah (`src/algorithms.cpp`, fungsi `selectionSortRanking`).

### 1.4 Pseudocode
```text
function selectionSortRanking(arr):
    n = size(arr)
    for i = 0 to n-2:
        best = i
        for j = i+1 to n-1:
            if lebihPrioritas(arr[j], arr[best]):
                best = j
        if best != i:
            swap(arr[i], arr[best])   // tukar seluruh record

function lebihPrioritas(a, b):
    if a.S != b.S: return a.S > b.S
    if a.M1 != b.M1: return a.M1 > b.M1
    return a.ID < b.ID
```

### 1.5 Trace (contoh tie-break, dari uji)
Input (skor/M1/ID): `(80,70,ID10), (80,90,ID2), (90,10,ID3), (80,90,ID1), (80,70,ID7)`

Langkah utama Selection Sort (pilih elemen paling prioritas ke posisi i):
- i=0, kandidat terbaik = ID3 (S tertinggi 90) -> swap posisi 0 dengan ID3.
- i=1, sisa skor 80: pilih M1 terbesar (90) lalu ID terkecil -> ID1.
- i=2, pilih ID2 (S 80, M1 90).
- i=3, pilih M1 70 dengan ID terkecil -> ID7.
- i=4, sisa ID10.

Hasil: `ID3, ID1, ID2, ID7, ID10` (PASS uji `sort tie-break`).

### 1.6 Kompleksitas
- Waktu: **O(n^2)** (dua loop bersarang; perbandingan ~ n*(n-1)/2), best/worst sama untuk bentuk dasar Selection Sort.
- Ruang tambahan: **O(1)** di luar array input (hanya variabel indeks + 1 temp swap).
- Swap: maksimum **n-1** kali (satu per posisi luar bila perlu).

## 2. Linear Search manual

### 2.1 Pencarian ID (atribut kunci)
- Fungsi: `linearSearchById(const LinkedList&, id)` (`src/algorithms.cpp`).
- Cara: traversal pointer `Node* current = head; while (current) { if (current->data.id == id) return current; current = current->next; }`.
- Hasil: pointer node (atau `nullptr` jika tidak ada). Tidak memakai `std::find`.

Pseudocode:
```text
function linearSearchById(list, key):
    cur = list.head
    while cur != null:
        if cur.data.id == key:
            return cur
        cur = cur.next
    return null
```

### 2.2 Pencarian atribut domain (nama peralatan)
- Fungsi: `linearSearchByName(const LinkedList&, key)` (`src/algorithms.cpp`).
- Cara: Linear Search traversal seluruh node; cocokkan **substring case-insensitive** (`containsIgnoreCase` / `toLowerAscii` manual).
- Hasil: `std::vector<const Node*>` semua node yang cocok (bisa 0, 1, atau banyak).

Pseudocode:
```text
function linearSearchByName(list, key):
    results = []
    cur = list.head
    while cur != null:
        if containsIgnoreCase(cur.data.nama, key):
            results.push_back(cur)
        cur = cur.next
    return results
```

### 2.3 Trace (konsep)
Dataset ID 1..30, cari ID "23":
- cek ID1 != 23, ID2 != 23, ..., ID23 == 23 -> **ditemukan** (23 langkah pada urutan ini).

Cari ID "999":
- cek ID1..ID30 semua tidak cocok, `current` menjadi `nullptr` -> **tidak ditemukan** (30 langkah).

Cari nama "kulkas" (case-insensitive):
- traversal semua 30 node; node bernama "Kulkas ..." masuk ke hasil; node lain di-skip.

### 2.4 Kompleksitas
- Waktu: **O(n)** per pencarian (best case O(1) jika ketemu di awal; worst case O(n) jika di akhir/tidak ada).
- Ruang tambahan: **O(1)** untuk pencarian ID; **O(k)** untuk hasil pencarian nama (k = jumlah match).

## 3. Call Stack (fungsi bertingkat nyata)

### 3.1 Alur nyata
Alur yang dipakai:
```text
showRanking(list, params, scoreResult, trace)
  -> buildRanking(list, params, scoreResult, trace)
       -> calculateScores(list, params)          // hitung/normalisasi/agregasi
       -> selectionSortRanking(ranking, trace)   // sort ranking VALID
```

Ini adalah **pemanggilan fungsi nyata** (runtime call stack C++). Tidak ada struktur data `CallStack` palsu untuk menggantikan call stack mesin.

### 3.2 Bukti jejak masuk/keluar
`CallTrace` hanya mencatat event ENTER/EXIT untuk keperluan dokumentasi/bukti (bukan pengganti call stack). Hasil aktual (`data/stage05_test.log`):

```text
INFO call trace:
  ENTER showRanking
  ENTER buildRanking
  ENTER selectionSortRanking
  EXIT  selectionSortRanking
  EXIT  buildRanking
  EXIT  showRanking
```

Urutan menunjukkan nesting yang benar: `showRanking` memanggil `buildRanking`, lalu `buildRanking` memanggil `selectionSortRanking`; return terjadi berurutan dari dalam ke luar.

### 3.3 Lokasi kode
- `showRanking()` / `buildRanking()`: `src/algorithms.cpp`.
- `calculateScores()`: `src/scoring.cpp`.
- `selectionSortRanking()`: `src/algorithms.cpp`.
- Perekam trace: `CallTrace::enter/exit` (`src/algorithms.h/.cpp`).

## 4. Integrasi skor (konteks yang dipakai sort)

`calculateScores()` (`src/scoring.cpp`) menerapkan aturan proyek:
- Data kosong/tidak diketahui = `DATA_INCOMPLETE`; di luar rentang = `INVALID` (validasi di `src/candidate.cpp`).
- Record `DATA_INCOMPLETE`/`INVALID` dilewati (tidak masuk min-max, tidak diberi skor ranking, tidak masuk ranking).
- Normalisasi min-max pada record VALID (dataset/skenario sama): BENEFIT `100*(x-min)/(max-min)`, COST `100*(max-x)/(max-min)`.
- `max == min` => skor 50 (dicatat di `notes`).
- M1 = 0.35*daya + 0.40*durasi + 0.25*frekuensi (semua COST).
- M2 = 0.40*potensi(BENEFIT) + 0.35*gap(COST) + 0.25*biaya(COST); potensi = clamp(0, baseline-setelah).
- S = 0.50*M1 + 0.50*M2. Presisi internal `double`; tampilan 2 desimal dilakukan saat formatting output (bukan pembulatan sebelum agregasi).

Parameter simulasi (eksplisit, bukan tarif resmi): `hariPerPeriode=30`, `tarifRpPerKwh=1500.0`.

## 5. Bukti uji (aktual)

Perintah build (PASS, exit 0):
```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Isrc \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp src/scoring.cpp src/algorithms.cpp tests/stage05_test.cpp \
  -o stage05_test
```

Perintah run (PASS, exit 0):
```bash
./stage05_test | tee data/stage05_test.log
```

Cakupan uji `tests/stage05_test.cpp`:
- Selection Sort: data kosong, 1 elemen, urutan terbalik, skor seri + tie-break (skor desc, M1 desc, ID asc), verifikasi seluruh record tertukar.
- Linear Search: list kosong, ID ditemukan/tidak ditemukan, nama substring case-insensitive (banyak hasil / tidak ada).
- Call stack: trace ENTER/EXIT menunjukkan nesting `showRanking -> buildRanking -> selectionSortRanking`.
- Dataset nyata `data/dataset_synthetic.csv` (30 record, seed 42): 30 VALID dihitung, ranking 30 terurut, tie case ID 23/24 (S & M1 sama) menempatkan ID 23 sebelum 24, search ID 23 ditemukan, ID 999 tidak ditemukan, nama "kulkas" ditemukan, ID 30 ditemukan.

Hasil ringkas (dari `data/stage05_test.log`):
- `SUMMARY checks=26 failures=0 -> PASS`
- Top 5: ID30 (S=77.5007,M1=95), ID19, ID9, ID6, ID10.
- Tie case: pos23=12 pos24=13, S sama 73.2026, M1 sama 82.2661.

## 6. Batasan
- Tahap ini belum mengimplementasikan menu console penuh M1/M2/CRUD interaktif (tahap 06-09).
- Ranking diuji pada jalur fungsi bertingkat nyata; belum ada UI menu loop tahap akhir.
- Output angka di log uji memakai presisi default stream C++ (bukti internal); formatting 2 desimal untuk UI disiapkan saat tahap menu/output.
