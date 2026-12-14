# DESAIN — K02 Pemantauan dan Optimalisasi Konsumsi Energi

Dokumen ini adalah rancangan tahap 02 (IPO, pseudocode, struktur data, flowchart, kompleksitas).
**Bukan** source code aplikasi. Implementasi C++17 dikerjakan pada tahap berikutnya.

Rujukan: `PROJECT_SPEC.md`, `01_analisis_spesifikasi.md`. Bobot/formula tidak diubah.
Semua angka tarif/parameter energi adalah **asumsi simulasi**, bukan tarif resmi atau bukti empiris.

---

## 1. Ringkasan sistem

- Aplikasi console C++17, menu teks, data in-memory pada **linked list manual**.
- Dataset: tepat **30 record sintetis/fiktif**, seed default `42`, reproducible.
- Dua modul: **M1-Pemantauan** dan **M2-Optimalisasi**.
- Skor akhir: `S = 0.50*M1 + 0.50*M2`.
- Normalisasi min–maks dilakukan di antara record **VALID** pada dataset & skenario yang sama.
- Ranking hanya memuat record **VALID**; record `DATA_INCOMPLETE`/`INVALID` tidak diranking.
- Enam materi RPS terintegrasi: Selection Sort, Linear Search, Pointer, Linked List manual, Stack LIFO manual, Call Stack.

### 1.1 Asumsi simulasi yang disepakati (dinyatakan di program/laporan)
| Parameter | Nilai desain | Catatan |
|---|---|---|
| `SEED` | `42` | seed sama + algoritma sama => dataset sama |
| `JUMLAH_RECORD` | `30` | tepat 30 |
| `HARI_PER_PERIODE` | `30` hari/bulan | konsisten semua record |
| `TARIF_RP_PER_KWH` | parameter simulasi (mis. `1444.7`) | **bukan** tarif resmi; ditampilkan di program |
| Definisi durasi | `durasi_jam_per_hari` = total jam pemakaian per hari (semua sesi) | unit `jam/hari` |
| Definisi frekuensi | `frekuensi_kali_per_hari` = jumlah sesi per hari | dipakai **hanya** untuk indikator M1, **tidak** dikalikan ulang ke energi (mencegah hitung ganda) |
| Energi baseline | `daya_watt/1000 * durasi_jam_per_hari * HARI_PER_PERIODE` | kWh/bulan |
| Energi setelah skenario hemat | `baseline * (1 - realisasi_penghematan_persen/100)` | kWh/bulan |
| Kategori skor (asumsi awal) | `S>=80` Sangat Baik; `65<=S<80` Baik; `50<=S<65` Cukup; `S<50` Perlu Optimalisasi | label simulasi internal, bukan penilaian resmi |

> Catatan: definisi biaya energi memakai **konsumsi simulasi setelah skenario hemat** (`energi_setelah * tarif`). Jika dosen menghendaki baseline, nilai ini mudah diubah karena ditulis sebagai satu fungsi terpisah.

---

## 2. IPO keseluruhan

### 2.1 Input
- Dataset 30 `Candidate` (dari generator seed 42 atau file).
- Parameter simulasi: `seed=42`, `hari_per_periode=30`, `tarif_rp_per_kwh`, target per record.
- Pilihan menu pengguna (angka menu, kunci pencarian, input CRUD).

### 2.2 Proses
1. Muat/generate data -> validasi per record -> status `VALID` / `DATA_INCOMPLETE` / `INVALID`.
2. Simpan record ke linked list (`Node`).
3. Hitung indikator M1 (COST) dan M2 (BENEFIT/COST) dengan normalisasi min–maks antar record VALID.
4. Agregasi: `M1`, `M2`, lalu `S = 0.50*M1 + 0.50*M2`.
5. Urutkan ranking record VALID dengan Selection Sort (manual).
6. Cari record dengan Linear Search (manual).
7. Operasi CRUD & undo via Stack LIFO manual.
8. Simpan/muat ke file lokal; tampilkan jejak call stack fungsi bertingkat.

### 2.3 Output
- Tabel data + status validasi (+ alasan bila tidak VALID).
- Tabel skor indikator, M1, M2, S (tampil **2 desimal**; presisi internal disimpan).
- Ranking record VALID + kategori.
- Hasil pencarian, log aksi/undo, konfirmasi simpan/muat.
- File output teks/CSV sederhana (lokal workspace).

### 2.4 Alur besar
`Inisialisasi -> Menu -> (Generate/Load) -> Validasi -> Linked List -> Hitung Skor -> Ranking/Search/CRUD/Undo -> Simpan -> Selesai`

---

## 3. IPO per modul

### 3.1 Modul M1 — Pemantauan
| Tahap | Uraian |
|---|---|
| **Input** | `daya_watt`, `durasi_jam_per_hari`, `frekuensi_kali_per_hari` dari record **VALID** |
| **Proses** | 1) kumpulkan nilai tiap indikator antar record VALID; 2) cari `min`,`max`; 3) normalisasi COST; 4) `max==min` => skor 50; 5) agregasi berbobot |
| **Output** | `skor_daya`, `skor_durasi`, `skor_frekuensi` (0–100), `M1 = 0.35*skor_daya + 0.40*skor_durasi + 0.25*skor_frekuensi` |

Arah: **COST** (nilai lebih rendah = skor lebih tinggi). Bobot: 35% + 40% + 25% = 100%.

### 3.2 Modul M2 — Optimalisasi
| Tahap | Uraian |
|---|---|
| **Input** | `daya_watt`, `durasi_jam_per_hari`, `realisasi_penghematan_persen`, `target_penghematan_persen`, `tarif_rp_per_kwh`, `HARI_PER_PERIODE` dari record **VALID** |
| **Proses** | 1) `baseline = daya/1000*durasi*hari`; 2) `setelah = baseline*(1-realisasi/100)`; 3) `potensi = max(0, baseline-setelah)`; 4) `gap = abs(target-realisasi)`; 5) `biaya = setelah*tarif`; 6) normalisasi BENEFIT (potensi) & COST (gap, biaya); 7) agregasi |
| **Output** | `skor_potensi`, `skor_gap`, `skor_biaya` (0–100), `M2 = 0.40*skor_potensi + 0.35*skor_gap + 0.25*skor_biaya` |

Arah: **BENEFIT** untuk potensi penghematan; **COST** untuk kesenjangan target dan biaya energi. Bobot: 40% + 35% + 25% = 100%.

### 3.3 Agregasi akhir
```
S = 0.50 * M1 + 0.50 * M2
```
Simpan `M1, M2, S` sebagai `double` presisi penuh; cetak 2 desimal (`fixed, setprecision(2)` pada tahap implementasi).

---

## 4. Struktur data

### 4.1 `Candidate` (record peralatan energi)
| Field | Tipe desain | Satuan | Sumber | Aturan validasi |
|---|---|---|---|---|
| `id` | string/int | - | input | wajib, unik, tidak kosong |
| `nama` | string | - | input | wajib, tidak kosong |
| `daya_watt` | double | Watt | input | `1..100000` |
| `durasi_jam_per_hari` | double | jam/hari | input | `0..24` |
| `frekuensi_kali_per_hari` | double | kali/hari | input | `0..1000` |
| `target_penghematan_persen` | double | % | input | `0..100` |
| `realisasi_penghematan_persen` | double | % | input | `0..100` |
| `status` | enum | - | hasil validasi | `VALID`, `DATA_INCOMPLETE`, `INVALID` |
| `alasan` | string | - | hasil validasi | alasan bila tidak VALID |
| `baseline_kwh` | double | kWh/bulan | turunan | dihitung dari daya/durasi/hari |
| `potensi_kwh` | double | kWh/bulan | turunan | `max(0, baseline - setelah)` |
| `gap_target` | double | % poin | turunan | `abs(target - realisasi)` |
| `biaya_rp` | double | Rp/bulan | turunan | `setelah * tarif` |
| `skor_daya, skor_durasi, skor_frekuensi` | double | 0–100 | hasil hitung M1 | - |
| `skor_potensi, skor_gap, skor_biaya` | double | 0–100 | hasil hitung M2 | - |
| `m1, m2, s` | double | 0–100 | agregasi | - |

Contoh rancangan (bukan implementasi final):
```text
struct Candidate {
    string id, nama;
    double daya_watt, durasi_jam_per_hari, frekuensi_kali_per_hari;
    double target_penghematan_persen, realisasi_penghematan_persen;
    Status status; string alasan;
    double baseline_kwh, potensi_kwh, gap_target, biaya_rp;
    double skor_daya, skor_durasi, skor_frekuensi;
    double skor_potensi, skor_gap, skor_biaya;
    double m1, m2, s;
};
```

### 4.2 `Node` (node linked list manual)
```text
struct Node {
    Candidate data;
    Node* next;
};
```

### 4.3 Linked List manual
```text
struct LinkedList {
    Node* head;   // pointer node pertama
    Node* tail;   // pointer node terakhir (mempercepat append)
    int   count;  // jumlah node
};
```
- Dibuat manual; **tidak** memakai `std::list`.
- Operasi: `append`, `insertAt`, `removeById`, `findById`, `findByName`, `traverse/print`, `clear`.
- `head`/`tail` bernilai `nullptr` saat kosong; `count` konsisten.
- Setiap node dialokasikan `new Node{...}` dan dibebaskan `delete` saat hapus/clear (tahap implementasi).

### 4.4 Pointer & linked list — penjelasan
- **Pointer** `Node* next` menghubungkan node secara dinamis tanpa array kontigu.
- `head` menunjuk node pertama; `tail` menunjuk node terakhir sehingga tambah di akhir **O(1)**.
- Traversal `Node* cur = head; while (cur) { ...; cur = cur->next; }` untuk tampil/hitung/cari (O(n)).
- CRUD memakai pointer untuk menyambung/memutus (`prev->next = cur->next`) tanpa memindah seluruh data.
- Passing `Candidate*`/`Candidate&` ke fungsi validasi/hitung/sort menghindari salinan besar dan memungkinkan update in-place.
- **Swap saat sorting**: menukar isi `data` antar node (atau menukar pointer) tetap Selection Sort manual.

### 4.5 Stack LIFO manual (undo)
```text
struct Action {
    ActionType type;   // TAMBAH, UBAH, HAPUS
    string id;
    Candidate snapshot;
};
struct ActionStack {
    Action items[MAX_ACTION];  // array manual, mis. MAX_ACTION = 100
    int top;                   // -1 = kosong
};
```
- `push`, `pop`, `peek` **O(1)**; cek overflow (`top == MAX_ACTION-1`) & underflow (`top == -1`).
- **Tidak** memakai `std::stack`.
- Undo: `pop` aksi terakhir dan pulihkan keadaan linked list sesuai snapshot.

---

## 5. Menu aplikasi (rancangan)
```
=== K02 Pemantauan & Optimalisasi Konsumsi Energi ===
 1. Generate dataset 30 record (seed 42)
 2. Muat dataset dari file
 3. Tampilkan semua data + status
 4. Hitung skor M1, M2, S
 5. Lihat ranking (Selection Sort)
 6. Cari data (Linear Search: ID / nama)
 7. Tambah data
 8. Ubah data
 9. Hapus data
10. Undo aksi terakhir (Stack)
11. Simpan dataset/hasil ke file
12. Demo call stack (jejak fungsi bertingkat)
 0. Keluar
```
Setiap aksi yang mengubah data (`7/8/9`) melakukan `push` ke ActionStack.

---

## 6. Validasi & status data

### 6.1 Urutan validasi satu record
1. **Cek kelengkapan**: field wajib (`id`, `nama`, `daya_watt`, `durasi_jam_per_hari`, `frekuensi_kali_per_hari`, `target_penghematan_persen`, `realisasi_penghematan_persen`) ada dan bukan "tidak diketahui"/kosong/NaN.
   - Gagal => `DATA_INCOMPLETE` (BUKAN skor 0).
2. **Cek tipe & rentang**:
   - `daya_watt` harus numerik dan `1..100000`.
   - `durasi_jam_per_hari` `0..24`.
   - `frekuensi_kali_per_hari` `0..1000`.
   - `target_penghematan_persen` `0..100`; `realisasi_penghematan_persen` `0..100`.
   - `id` unik; duplikat => `INVALID`.
   - Gagal => `INVALID` + alasan.
3. Lolos => `VALID`.

### 6.2 Aturan status
| Status | Arti | Perlakuan |
|---|---|---|
| `VALID` | lengkap & dalam rentang | dihitung, dinormalisasi, diranking |
| `DATA_INCOMPLETE` | ada field wajib kosong/tidak diketahui | ditampilkan, **tidak** diskor 0, **tidak** diranking |
| `INVALID` | tipe salah / di luar rentang / duplikat / inkonsisten | ditampilkan + alasan, **tidak** diranking |

- Normalisasi min–maks memakai **hanya record VALID** pada dataset & skenario yang sama.
- Jika setelah filter tidak ada VALID: ranking kosong, tampilkan pesan (bukan crash).
- Jika pada suatu indikator `max == min` di antara record VALID: skor indikator = **50** untuk semua record VALID + catatan.

### 6.3 Validasi input interaktif (CRUD)
- Angka: parse aman; gagal parse => tolak dengan pesan, jangan mengubah data.
- Rentang: pakai aturan 6.1; data baru di luar rentang boleh ditolak atau disimpan sebagai `INVALID` sesuai kebutuhan demo (default: **tolak** agar dataset bersih, sedangkan record hasil generate/load yang invalid tetap ditampilkan berstatus).
- `id` duplikat saat tambah => tolak.

---

## 7. Error handling
| Kondisi | Perlakuan |
|---|---|
| Pilihan menu bukan angka/tidak valid | pesan error, kembali ke menu |
| Parse angka gagal | pesan, batalkan aksi |
| Linked list kosong | pesan "data kosong", lanjut menu |
| `find` tidak ketemu | pesan "tidak ditemukan" |
| Stack underflow (undo tanpa aksi) | pesan "tidak ada aksi untuk di-undo" |
| Stack overflow | pesan "riwayat undo penuh" |
| File gagal dibuka/simulasi | pesan error + status `FAIL`, tidak crash |
| Dataset 0 record VALID | ranking kosong + penjelasan |
| `max == min` indikator | skor 50 + penjelasan |
| Memori gagal alokasi (`new`) | tangkap `std::bad_alloc`, pesan, hentikan operasi dengan aman |

---

## 8. Pseudocode

### 8.1 Normalisasi
```text
function scoreBenefit(x, min, max):
    if max == min: return 50
    return 100 * (x - min) / (max - min)

function scoreCost(x, min, max):
    if max == min: return 50
    return 100 * (max - x) / (max - min)
```

### 8.2 Validasi
```text
function validate(c):
    if anyRequiredMissing(c): return (DATA_INCOMPLETE, "field wajib kosong/tidak diketahui")
    if c.id empty or duplicate(c.id): return (INVALID, "id kosong/duplikat")
    if not (1 <= c.daya_watt <= 100000): return (INVALID, "daya di luar rentang")
    if not (0 <= c.durasi <= 24): return (INVALID, "durasi di luar rentang")
    if not (0 <= c.frekuensi <= 1000): return (INVALID, "frekuensi di luar rentang")
    if not (0 <= c.target <= 100) or not (0 <= c.realisasi <= 100):
        return (INVALID, "persentase di luar 0..100")
    return (VALID, "")
```

### 8.3 Hitung skor M1 & M2
```text
function hitungSemuaSkor(list, hari, tarif):
    valid = filter list where status == VALID
    if valid.empty: return

    // M1 min/max
    minDaya, maxDaya = minMax(valid, daya)
    minDur,  maxDur  = minMax(valid, durasi)
    minFrek, maxFrek = minMax(valid, frekuensi)

    // M2 turunan + min/max
    for c in valid:
        c.baseline = c.daya/1000 * c.durasi * hari
        c.setelah  = c.baseline * (1 - c.realisasi/100)
        c.potensi  = max(0, c.baseline - c.setelah)
        c.gap      = abs(c.target - c.realisasi)
        c.biaya    = c.setelah * tarif

    minPot, maxPot = minMax(valid, potensi)
    minGap, maxGap = minMax(valid, gap)
    minBia, maxBia = minMax(valid, biaya)

    for c in valid:
        c.skor_daya   = scoreCost(c.daya, minDaya, maxDaya)
        c.skor_durasi = scoreCost(c.durasi, minDur, maxDur)
        c.skor_frek   = scoreCost(c.frekuensi, minFrek, maxFrek)
        c.skor_potensi = scoreBenefit(c.potensi, minPot, maxPot)
        c.skor_gap     = scoreCost(c.gap, minGap, maxGap)
        c.skor_biaya   = scoreCost(c.biaya, minBia, maxBia)

        c.m1 = 0.35*c.skor_daya + 0.40*c.skor_durasi + 0.25*c.skor_frek
        c.m2 = 0.40*c.skor_potensi + 0.35*c.skor_gap + 0.25*c.skor_biaya
        c.s = 0.50*c.m1 + 0.50*c.m2
```

### 8.4 Ranking (Selection Sort manual)
```text
function lebihPrioritas(a, b):
    if a.s != b.s: return a.s > b.s        // desc
    if a.m2 != b.m2: return a.m2 > b.m2    // tie-breaker 1
    return a.id < b.id                     // tie-breaker 2 (asc)

function selectionSortRanking(arr):         // arr = record VALID
    n = arr.size
    for i = 0 to n-2:
        best = i
        for j = i+1 to n-1:
            if lebihPrioritas(arr[j], arr[best]): best = j
        if best != i: swap(arr[i], arr[best])
```

### 8.5 Searching (Linear Search manual)
```text
function cariById(list, key):
    cur = list.head
    while cur != null:
        if cur.data.id == key: return cur
        cur = cur.next
    return null

function cariByNama(list, key):              // substring case-insensitive sederhana
    hasil = []
    cur = list.head
    while cur != null:
        if containsIgnoreCase(cur.data.nama, key): hasil.add(cur)
        cur = cur.next
    return hasil
```

### 8.6 Stack (undo)
```text
function push(st, aksi):
    if st.top == MAX_ACTION-1: error "riwayat penuh"
    st.top = st.top + 1
    st.items[st.top] = aksi

function pop(st):
    if st.top == -1: error "tidak ada aksi"
    a = st.items[st.top]
    st.top = st.top - 1
    return a

function peek(st):
    if st.top == -1: return null
    return st.items[st.top]
```

### 8.7 Simpan / muat
```text
function simpan(list, path):
    buka file (tulis); if gagal: return FAIL
    for c in list: tulis baris CSV (id,nama,daya,durasi,frekuensi,target,realisasi)
    tutup; return PASS

function muat(list, path):
    buka file (baca); if gagal: return FAIL
    kosongkan list
    for tiap baris: parse -> Candidate -> validate -> append ke list
    tutup; return PASS
```

### 8.8 Menu utama
```text
function main():
    list = kosong; stack = kosong
    loop:
        tampilkanMenu()
        pilih = bacaPilihan()
        switch pilih:
            1: generate30(list, seed=42)
            2: muat(list, path)
            3: tampilkan(list)
            4: hitungSemuaSkor(list, hari=30, tarif)
            5: ranking(list)                 // selection sort
            6: cari(list)
            7: tambah(list, stack)
            8: ubah(list, stack)
            9: hapus(list, stack)
           10: undo(list, stack)
           11: simpan(list, path)
           12: demoCallStack()
            0: break
            default: pesan error
    return 0
```

### 8.9 Call stack fungsi bertingkat
```text
main()
  -> prosesRanking(list)
       -> hitungSemuaSkor(list)
            -> normalisasiIndikator(nilai[], arah)
       -> selectionSortRanking(arr)
```
Jejak dapat dicetak (mis. `[call] main -> prosesRanking -> hitungSemuaSkor -> normalisasiIndikator`) untuk membuktikan pemanggilan bertingkat.

---

## 9. Aturan ranking (eksplisit)
1. Kandidat ranking = record berstatus **VALID** saja.
2. Hitung `M1`, `M2`, `S` pada record VALID dengan normalisasi antar record VALID (satu dataset/skenario).
3. Urutkan **Selection Sort manual** berdasarkan:
   - `S` **descending**;
   - jika `S` sama -> `M2` **descending**;
   - jika masih sama -> `id` **ascending** (stabil/deterministik).
4. Tampilkan peringkat 1..N, `id`, `nama`, `S` (2 desimal), `M1`/`M2` (2 desimal), kategori.
5. Record `DATA_INCOMPLETE`/`INVALID` ditampilkan terpisah, **tidak** diberi peringkat.
6. Jika tidak ada VALID: tampilkan "belum ada data VALID untuk diranking".

---

## 10. Flowchart Mermaid

### 10.1 Alur utama
```mermaid
flowchart TD
    A([Mulai]) --> B[Inisialisasi linked list dan stack]
    B --> C[Tampilkan menu]
    C --> D{Pilih menu}
    D -->|1 Generate| E[Generate 30 record seed 42]
    D -->|2 Muat| F[Muat dataset dari file]
    D -->|3 Tampil| G[Tampilkan data dan status]
    D -->|4 Hitung| H[Hitung skor M1 M2 S]
    D -->|5 Ranking| I[Selection Sort ranking]
    D -->|6 Cari| J[Linear Search]
    D -->|7-9 CRUD| K[Ubah linked list dan push stack]
    D -->|10 Undo| L[Pop stack dan pulihkan]
    D -->|11 Simpan| M[Simpan data ke file]
    D -->|12 Demo| N[Demo call stack]
    D -->|0 Keluar| Z([Selesai])
    E --> C
    F --> C
    G --> C
    H --> C
    I --> C
    J --> C
    K --> C
    L --> C
    M --> C
    N --> C
    D -->|tidak valid| O[Pesan error] --> C
```
`D -->|tidak valid|` untuk pilihan di luar daftar; efeknya kembali ke menu.

### 10.2 Input & validasi
```mermaid
flowchart TD
    A([Record masuk]) --> B{Field wajib lengkap?}
    B -- tidak --> C[status = DATA_INCOMPLETE]
    B -- ya --> D{Tipe numerik valid?}
    D -- tidak --> E[status = INVALID]
    D -- ya --> F{Semua nilai dalam rentang?}
    F -- tidak --> E
    F -- ya --> G{id unik?}
    G -- tidak --> E
    G -- ya --> H[status = VALID]
    C --> I[Simpan alasan]
    E --> I
    H --> J([Lolos untuk hitung/ranking])
```

### 10.3 Hitung skor
```mermaid
flowchart TD
    A([Mulai hitung]) --> B[Filter record VALID]
    B --> C{Ada record VALID?}
    C -- tidak --> D[Ranking kosong dan pesan]
    C -- ya --> E[Hitung baseline, setelah, potensi, gap, biaya]
    E --> F[Cari min dan max tiap indikator]
    F --> G{max == min?}
    G -- ya --> H[skor indikator = 50]
    G -- tidak --> I[Normalisasi COST atau BENEFIT]
    H --> J[Agregasi M1 dan M2]
    I --> J
    J --> K[S = 0.50 M1 + 0.50 M2]
    K --> L([Selesai])
    D --> L
```

### 10.4 Sorting / ranking
```mermaid
flowchart TD
    A([Mulai ranking]) --> B[Ambil record VALID]
    B --> C[Salin ke array untuk sort]
    C --> D[i = 0]
    D --> E{i < n-1?}
    E -- tidak --> K([Ranking selesai])
    E -- ya --> F[best = i; j = i+1]
    F --> G{j < n?}
    G -- tidak --> H{best != i?}
    H -- ya --> I[Swap arr i dan arr best]
    H -- tidak --> J[i = i+1]
    I --> J
    J --> E
    G -- ya --> L{arr j lebihPrioritas dari arr best?}
    L -- ya --> M[best = j]
    L -- tidak --> N[j = j+1]
    M --> N
    N --> G
```

### 10.5 Searching
```mermaid
flowchart TD
    A([Mulai cari]) --> B{Masukkan kunci ID atau nama}
    B --> C[cur = head]
    C --> D{cur != null?}
    D -- tidak --> E([Tidak ditemukan])
    D -- ya --> F{Cocok kunci?}
    F -- ya --> G([Kembalikan record])
    F -- tidak --> H[cur = cur.next]
    H --> D
```

### 10.6 Penyimpanan (simpan/muat)
```mermaid
flowchart TD
    A([Mulai]) --> B{Operasi?}
    B -- Simpan --> C[Buka file tulis]
    C --> D{Berhasil?}
    D -- tidak --> E([FAIL: pesan error])
    D -- ya --> F[Traversal list tulis CSV]
    F --> G[Tutup file dan PASS]
    B -- Muat --> H[Buka file baca]
    H --> I{Berhasil?}
    I -- tidak --> E
    I -- ya --> J[Kosongkan list]
    J --> K[Per baris: parse dan validasi]
    K --> L[Append ke linked list]
    L --> M[Tutup file dan PASS]
```

---

## 11. Analisis kompleksitas

| Operasi | Kompleksitas | Alasan |
|---|---|---|
| Selection Sort ranking | **O(n²)** waktu, O(1) ruang tambahan | dua loop bersarang memilih minimum/maksimum per posisi |
| Linear Search (ID/nama) | **O(n)** waktu | menelusuri node satu per satu; best case O(1) |
| Traversal linked list (tampil/hitung) | **O(n)** | kunjungi tiap node sekali |
| Append linked list (dengan `tail`) | **O(1)** | langsung sambung di `tail` |
| Insert/delete berdasarkan ID | **O(n)** cari + **O(1)** sambung/putus pointer | perlu traversal untuk menemukan posisi |
| `findById` | **O(n)** | traversal sampai ketemu |
| Stack push/pop/peek | **O(1)** | akses indeks `top` pada array tetap |
| Validasi 30 record | **O(n)** | satu lintasan per record |
| Hitung min/max + normalisasi 6 indikator | **O(6n) = O(n)** | beberapa lintasan linear, konstanta tetap |
| Simpan/muat file | **O(n)** | traversal list per baris |
| Memori penyimpanan | **O(n)** | satu `Node` per record + array stack tetap |

Catatan: `n` = jumlah record (dataset 30). Untuk ranking, `n` kecil sehingga O(n²) tetap wajar; yang penting algoritma manual (bukan `std::sort`).

---

## 12. Keterlacakan 6 materi RPS
| Materi | Desain di dokumen ini |
|---|---|
| Sorting manual (Selection Sort) | §8.4, §9, §10.4 |
| Searching manual (Linear Search) | §8.5, §10.5 |
| Pointer | §4.2–4.4 (Node* next, head/tail, passing pointer) |
| Linked List manual | §4.3 (LinkedList head/tail/count) |
| Stack LIFO manual | §4.5, §8.6 |
| Call Stack | §8.9 (main -> prosesRanking -> hitungSemuaSkor -> normalisasiIndikator) |

---

## 13. Batasan tahap 02
- Tidak ada source code aplikasi (`*.cpp`/`*.hpp`) yang ditulis pada tahap ini.
- Pseudocode & struct di dokumen ini adalah rancangan, bukan implementasi final.
- Bobot/formula mengikuti `PROJECT_SPEC.md` tanpa perubahan.
