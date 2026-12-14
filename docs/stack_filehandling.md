# Stack Manual, Riwayat/Undo, dan File Handling (Tahap 09)

Dokumen ini menjelaskan implementasi Stack LIFO manual, integrasi riwayat/undo pada menu K02, format CSV, aturan load transactional, serta perbedaan Stack data aplikasi dan Call Stack runtime.

## 1. Stack LIFO manual

- Struktur: `k02::ActionStack` di `src/stack.h` / `src/stack.cpp`, berbasis node (`StackNode { ActionRecord data; StackNode* next; }`) dengan pointer `top_`.
- Operasi: `push`, `pop`, `peek`, `isEmpty`, `size`, `capacity`, `clear`, dan `snapshotTopDown`.
- Kapasitas tetap (`kDefaultCapacity = 100`, dapat diubah saat konstruksi) dan **pemeriksaan overflow**: `push` mengembalikan `false` bila `size_ >= capacity_` tanpa mengubah isi stack.
- Tidak memakai `std::stack`, `std::list`, atau kontainer STL untuk struktur stack.
- Sifat LIFO diuji: push `1,2,3` lalu `pop` menghasilkan `3,2,1`; `snapshotTopDown` juga mengembalikan urutan terbaru lebih dulu.

## 2. Riwayat aksi dan Undo

- `ActionRecord` menyimpan `type` (`ADD`/`UPDATE`/`DELETE`), deskripsi, `id`, dan salinan `Candidate before`.
- Aksi yang dapat di-undo:
  - `ADD`: undo menghapus record dengan `id` tersebut.
  - `UPDATE`: undo mengembalikan record ke `before`.
  - `DELETE`: undo menambahkan kembali `before` (diletakkan di akhir list).
- Menu opsi **8. Riwayat aksi (Stack LIFO) + Undo**: menampilkan isi stack dari terbaru ke terlama, kedalaman stack, lalu meminta konfirmasi `y/n`. Bila stack kosong tidak ada prompt (aman untuk input).
- Setelah load dataset baru berhasil, stack undo dibersihkan karena riwayat lama merujuk dataset sebelumnya.
- `state.hasScores` direset setiap perubahan data agar skor tidak dianggap segar.

## 3. Format CSV dan escaping

- Header tetap 12 kolom sesuai dataset K02.
- Penulisan: `csvEscape` membungkus field dengan tanda kutip bila memuat koma, kutip, atau baris baru; kutip di dalam field digandakan (`"` -> `""`).
- Pembacaan: parser CSV mendukung field berkuot, kutip ganda, dan mendeteksi kuot yang tidak tertutup sebagai baris tidak valid.
- Presisi `double` ditulis dengan `std::numeric_limits<double>::max_digits10` agar round-trip menghasilkan nilai yang sama.
- Nilai kosong/NaN ditulis sebagai field kosong dan dibaca kembali sebagai `NaN` (status `DATA_INCOMPLETE`).

## 4. Load transactional

`loadCandidatesCsvTransactional` memuat ke `LinkedList temporary` lebih dahulu. Data aktif hanya diganti jika:
- file dapat dibuka dan header valid (tidak fatal),
- tidak ada baris yang dilewati (`skipped == 0`),
- minimal satu record berhasil dimuat.

Jika ada baris rusak, field kurang, ID duplikat, kuot tidak tertutup, file kosong, atau file tidak ditemukan, load **dibatalkan** dan data aktif tidak berubah. Record berstatus `DATA_INCOMPLETE`/`INVALID` tetap boleh dimuat bila strukturnya valid; status tersebut membuatnya tidak masuk ranking, bukan menggagalkan load.

## 5. Penanganan error file

- File tidak ditemukan / tidak dapat dibuka: pesan fatal, load gagal.
- File kosong: header tidak ditemukan, load gagal.
- Header tidak sesuai/rusak: load gagal.
- Jumlah kolom kurang/lebih, angka tidak valid, ID duplikat: load dibatalkan (transactional).
- Error tulis (mis. direktori tidak ada / stream gagal): `saveCandidatesCsv` mengembalikan `false` dengan pesan yang jelas.

## 6. Stack data aplikasi vs Call Stack runtime

| Aspek | Stack data aplikasi (`ActionStack`) | Call Stack runtime |
|---|---|---|
| Tujuan | Menyimpan riwayat aksi untuk Undo (LIFO) | Mengelola pemanggilan fungsi (return address, frame lokal) |
| Pengelola | Kode aplikasi (`push`/`pop` eksplisit) | Runtime/compiler otomatis |
| Isi | `ActionRecord` (aksi + data sebelum) | Stack frame fungsi |
| Kapasitas | Tetap, overflow diperiksa manual | Terbatas oleh memori/OS; overflow = stack overflow |
| Contoh di K02 | Undo tambah/ubah/hapus | `showRanking() -> buildRanking() -> calculateScores()` dan `selectionSortRanking()` |

Keduanya sama-sama LIFO, tetapi Stack aplikasi adalah struktur data eksplisit milik program, sedangkan Call Stack dikelola runtime saat fungsi saling memanggil.
