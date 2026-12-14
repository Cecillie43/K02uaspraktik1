# Pointer, Linked List, dan CRUD — K02

Dokumen tahap 04. Implementasi: `src/candidate.h/.cpp`, `src/linked_list.h/.cpp`, `src/csv_loader.h/.cpp`.
Uji: `tests/stage04_test.cpp` + `tests/fixtures/csv_with_bad_rows.csv`.

Materi yang dibuktikan: **Pointer**, **Linked List manual**, **CRUD**, **traversal**, **kompleksitas**, dan **memori aman**.
Tidak memakai `std::list`, `std::forward_list`, `std::find`, atau `std::sort`.

---

## 1. Struktur `Candidate`

`Candidate` adalah record peralatan energi K02 (field sesuai dataset CSV tahap 03).

| Field | Tipe | Satuan | Keterangan |
|---|---|---|---|
| `id` | `std::string` | - | kunci unik, dipakai pencarian/update/delete |
| `nama` | `std::string` | - | nama peralatan (fiktif) |
| `dayaWatt` | `double` | Watt | indikator M1 |
| `durasiJamPerHari` | `double` | jam/hari | indikator M1 |
| `frekuensiKaliPerHari` | `double` | kali/hari | indikator M1 |
| `targetPenghematanPersen` | `double` | % | target M2 |
| `realisasiPenghematanPersen` | `double` | % | realisasi M2 |
| `hariPerPeriode` | `int` | hari | asumsi periode (30) |
| `tarifRpPerKwh` | `double` | Rp/kWh | asumsi simulasi (1500) |
| `status` | `CandidateStatus` | - | `VALID`, `DATA_INCOMPLETE`, `INVALID` |
| `alasan` | `std::string` | - | alasan bila tidak VALID |
| `dataOrigin` | `std::string` | - | harus `SYNTHETIC` |
| `seed` | `int` | - | seed dataset (42) |

Nilai tidak diketahui memakai **sentinil eksplisit**, bukan 0:
- field `double` tidak diketahui -> `std::numeric_limits<double>::quiet_NaN()`
- field `int` tidak diketahui -> `-1`

`validateCandidate()` mengembalikan status dan alasan. Urutan: `DATA_INCOMPLETE` (field kosong/tidak diketahui) lebih dulu, lalu `INVALID` (bukan angka valid/di luar rentang/`data_origin` salah), selain itu `VALID`.

---

## 2. Struktur `Node` dan `LinkedList`

```cpp
struct Node {
    Candidate data;
    Node* next = nullptr;
};

class LinkedList {
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    int count_ = 0;
};
```

- `head_` menyimpan **alamat** node pertama.
- `next` menyimpan **alamat** node berikutnya; node terakhir `next == nullptr`.
- `tail_` menyimpan alamat node terakhir (optimasi tambah di akhir menjadi O(1)).
- `count_` menyimpan jumlah node agar `count()` O(1).
- List kosong: `head_ == nullptr`, `tail_ == nullptr`, `count_ == 0`.

### 2.1 Alamat secara konseptual

Alamat aktual berbeda setiap program berjalan (ASLR/allocator). Berikut ilustrasi konseptual tiga node:

```
variabel stack                 heap
+-----------+          +----------------------+      +----------------------+      +----------------------+
| head_     | -------> | Node A               |      | Node B               |      | Node C               |
|  = 0x1000 |          | data = Candidate A   |      | data = Candidate B   |      | data = Candidate C   |
+-----------+          | next = 0x1040  ------+----> | next = 0x1080  ------+----> | next = nullptr       |
                       +----------------------+      +----------------------+      +----------------------+
| tail_     | ---------------------------------------------------------------------------> (Node C, 0x1080)
|  = 0x1080 |
+-----------+
```

Poin penting:
- `head_` bukan salinan data; ia hanya menyimpan **alamat** node.
- Mengubah `head_ = head_->next` memindahkan awal list tanpa memindahkan data.
- `tail_->next = node` menyambungkan node baru di akhir.
- `nullptr` menandai akhir list dan wajib diperiksa sebelum dereference.

### 2.2 Traversal

```text
current = head_
while current != nullptr:
    proses(current->data)
    current = current->next
```

Implementasi menyediakan `forEach()` (baca) dan `forEachMutable()` (ubah), serta `displayTo()` untuk traverse + cetak tabel.

---

## 3. Operasi linked list dan rewiring pointer

| Operasi | Fungsi | Perubahan pointer |
|---|---|---|
| insert depan | `insertFront` | `node->next = head_`, `head_ = node` |
| insert belakang | `insertBack` | `tail_->next = node`, `tail_ = node` |
| insert posisi | `insertAt` | traverse ke `index-1`, `node->next = prev->next`, `prev->next = node` |
| cari | `findById` | traverse `head_` sampai `id` cocok |
| update | `updateById` | cari node, ganti `data` (id dipertahankan) |
| hapus depan | `removeFront` | simpan `victim = head_`, `head_ = head_->next`, `delete victim` |
| hapus belakang | `removeBack` | traverse ke node sebelum `tail_`, putus `prev->next = nullptr`, `tail_ = prev`, `delete victim` |
| hapus posisi | `removeAt` | traverse ke `index-1`, `prev->next = victim->next`, `delete victim` |
| hapus id | `removeById` | cari `prev`, putus `prev->next = victim->next`, `delete victim` |
| hitung | `count` | baca `count_` O(1) |
| hapus semua | `clear` | traversal, simpan `next` sebelum `delete`, reset `head_/tail_/count_` |

Contoh rewiring hapus tengah (B):

```
sebelum: head_ -> A -> B -> C -> nullptr
sesudah: head_ -> A ------> C -> nullptr
                   prev->next = victim->next
                   delete victim (B)
```

Setiap `insert` menolak `id` duplikat (`containsId`) agar kunci unik dan operasi by-ID deterministik.

---

## 4. Keamanan pointer & memori

1. **Selalu cek `nullptr`** sebelum `->`/dereference (mis. list kosong, hasil `findById`, akhir traversal).
2. **Satu `new` = satu `delete`.** Node dialokasikan pada insert dan dihapus pada remove/clear/destructor.
3. **Hindari double free**: setiap node dihapus tepat sekali; `removeById`/`removeAt` memutus pointer sebelum `delete`.
4. **Hindari dangling pointer**: setelah `delete`, pointer node tidak disimpan/dipakai lagi; `head_/tail_` direset bila perlu.
5. **Hindari memory leak**: `clear()` menghapus semua node; destructor memanggil `clear()`.
6. **`clear()` menyimpan `next` lebih dulu** sebelum `delete current`, agar traversal tetap aman.
7. **Copy dan move dinonaktifkan** (`= delete`) untuk mencegah dua objek memiliki node yang sama (double free).
8. **`head_/tail_/count_` dijaga konsisten** pada semua operasi (termasuk hapus node terakhir dan hapus lewat `tail_`).
9. Duplikasi ID ditolak saat insert sehingga tidak ada dua node dengan kunci sama.

Bukti: seluruh uji dijalankan dua kali, normal dan dengan `-fsanitize=address,undefined`; keduanya `exit 0` tanpa laporan leak/UB (lihat `data/stage04_test.log` dan `data/stage04_test_asan.log`).

---

## 5. Load CSV 30 record + validasi per baris

Fungsi: `loadCandidatesFromCsv(path, list)` -> `CsvLoadResult { loaded, skipped, fatal, fatalMessage, errors }`.

Alur:
1. Buka file; gagal buka -> `fatal`.
2. Baca header; harus tepat 12 kolom sesuai urutan dataset K02; jika tidak -> `fatal`.
3. Untuk setiap baris data (nomor baris fisik dihitung mulai 2):
   - baris kosong -> `skipped` + pesan nomor baris;
   - jumlah kolom != 12 -> `skipped` + pesan nomor baris (record **tidak** dimasukkan);
   - `id` kosong -> `skipped` + pesan nomor baris;
   - field numerik ada isi tetapi gagal parse -> `skipped` + pesan nomor baris + nama field (record **tidak** dimasukkan, tidak ada record parsial);
   - field numerik kosong -> disimpan sentinil (`NaN` / `-1`), lalu divalidasi menjadi `DATA_INCOMPLETE` (bukan 0);
   - nilai di luar rentang / `data_origin` bukan `SYNTHETIC` -> status `INVALID` + alasan, tetap dimasukkan (bisa ditampilkan, tidak masuk ranking);
   - `id` duplikat -> `skipped` + pesan nomor baris (tidak dimasukkan).
4. Record yang lolos dimasukkan ke linked list via `insertBack`.
5. Hasil: `loaded`, `skipped`, dan daftar error berisi nomor baris.

Catatan: kolom `status` pada CSV diperiksa sebagai enum yang dikenal, tetapi status final **dihitung ulang** dari nilai record. Dengan begitu status tidak bisa dipalsukan lewat file.

---

## 6. CRUD K02

| CRUD | Fungsi | Field |
|---|---|---|
| Create | `insertFront/insertBack/insertAt` | seluruh field `Candidate` |
| Read | `findById`, `forEach`, `displayTo` | `id`, `nama`, field numerik, `status` |
| Update | `updateById` | `nama`, daya, durasi, frekuensi, target, realisasi, status/alasan; `id` tetap |
| Delete | `removeFront/removeBack/removeAt/removeById` | by posisi atau `id` |

Dataset utama dimuat dari `data/dataset_synthetic.csv` (30 record `VALID`).

---

## 7. Uji skenario (tahap 04)

| Skenario | Cakupan |
|---|---|
| List kosong | `count=0`, `head/tail=nullptr`, find/remove/update gagal, `clear` aman |
| Satu node | `head==tail`, `next=nullptr`, find/update, hapus via `removeById`/`removeFront`/`removeBack` |
| Banyak node | traversal urutan, link `next`, update tengah, insert tengah/depan, hapus awal/akhir |
| Duplikat | insert dengan `id` sama ditolak (front/back/at) |
| Tidak ditemukan | find/update/remove/insertAt di luar indeks gagal tanpa mengubah list |
| Hapus semua posisi | awal, tengah, akhir via `removeAt`; sisa via `removeById`; berakhir kosong |
| Alamat/pointer | `head->next` menunjuk node kedua, `second->next` node ketiga, `tail` node terakhir, `third->next=nullptr` |
| CSV utama | `loaded=30`, `skipped=0`, 30 node, semua `VALID` |
| CSV rusak | baris 3 (angka salah), baris 4 (duplikat), baris 5 (kolom kurang) dilaporkan; baris 6 `INVALID`; baris 7 `DATA_INCOMPLETE`; baris gagal parse tidak masuk |
| Sanitizer | ASan + UBSan tanpa error/leak |

Hasil aktual: **80/80 check PASS**, `SUMMARY checks=80 failures=0 -> PASS`; ASan/UBSan `exit 0`.

---

## 8. Kompleksitas

`n` = jumlah node (dataset 30).

| Operasi | Waktu | Ruang tambahan | Catatan |
|---|---|---|---|
| `insertFront` | **O(1)** | O(1) | update `head_` |
| `insertBack` | **O(1)** | O(1) | memakai `tail_` |
| `insertAt(index)` | **O(n)** | O(1) | traverse ke posisi |
| `findById` | **O(n)** | O(1) | linear search manual, best case O(1) |
| `containsId` | **O(n)** | O(1) | memakai `findById` |
| `updateById` | **O(n)** | O(1) | cari + ganti data |
| `removeFront` | **O(1)** | O(1) | hapus head |
| `removeBack` | **O(n)** | O(1) | singly linked perlu predecessor `tail_` |
| `removeAt(index)` | **O(n)** | O(1) | traverse ke predecessor |
| `removeById` | **O(n)** | O(1) | cari + putus pointer |
| `count` / `empty` | **O(1)** | O(1) | baca `count_` |
| `clear` / destructor | **O(n)** | O(1) | hapus semua node |
| traversal (`forEach`/display) | **O(n)** | O(1) | kunjungi tiap node sekali |
| load CSV | **O(n)** | O(n) | parse + insert; memori list O(n) |

Catatan: `tail_` membuat append O(1), tetapi hapus-belakang tetap O(n) karena list singly linked harus mencari node sebelum `tail_`.
