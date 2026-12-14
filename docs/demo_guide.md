# Panduan Demo UAS — K02 (8–12 menit)

Tujuan demo: memperlihatkan aplikasi C++17 console, dataset 30 record sintetis, perhitungan
M1/M2/S, ranking, searching, enam materi RPS, serta save/load. Demo web statis opsional
(parity saja; bukan pengganti C++).

> Sebelum mulai: pastikan build berhasil. Jika demo terminal bermasalah, gunakan log di `data/`
> sebagai bukti cadangan. Jangan mengklaim hasil yang belum dijalankan.

## Persiapan (di luar hitungan menit)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Isrc \
  src/candidate.cpp src/linked_list.cpp src/csv_loader.cpp \
  src/scoring.cpp src/algorithms.cpp src/stack.cpp src/app.cpp src/main.cpp \
  -o k02_app
./k02_app
```

Alternatif bukti cepat: `./stage10_test`, `./stage11_test`, `./stage12_parity`.

## Skenario waktu

### 0:00–1:00 — Pembuka

- Sebutkan kelompok K02, tema pemantauan/optimalisasi konsumsi energi.
- Tegaskan: data **30 record sintetis**, seed 42; formula/bobot/tarif = asumsi simulasi UAS,
  bukan klaim empiris/tarif resmi.
- Sebutkan C++17 sebagai implementasi utama; demo web hanya antarmuka statis.

### 1:00–2:00 — Build & struktur

- Tunjukkan perintah build (di atas) dan exit 0.
- Tunjukkan struktur singkat: `src/`, `tests/`, `tools/`, `data/`, `docs/`, `web/`.
- Sebutkan larangan STL terlarang sudah diaudit: tanpa `std::sort/find/list/stack`.

### 2:00–3:30 — Load 30 data & tampilkan

Di menu aplikasi:

1. Pilih **`10`** → tekan **Enter** (path default `data/dataset_synthetic.csv`).
2. Pilih **`2`** untuk menampilkan tabel 30 record.
3. Jelaskan kolom penting: daya (W), durasi (jam/hari), frekuensi (kali/hari), target/realisasi (%),
   status. Tekankan frekuensi **tidak** dikalikan ganda ke energi.

### 3:30–5:00 — Hitung skor & ranking

1. Pilih **`5`** — tampilkan rincian skor indikator, M1, M2, S (2 desimal).
2. Pilih **`6`** — tampilkan ranking `VALID`.
3. Jelaskan:
   - `M1 = 0.35·daya + 0.40·durasi + 0.25·frekuensi` (COST).
   - `M2 = 0.40·potensi + 0.35·gap + 0.25·biaya`.
   - `S = 0.50·M1 + 0.50·M2`.
   - Selection Sort manual; tie-break S turun → M1 turun → ID naik (bukti ID 23 sebelum 24).
   - Hanya `VALID` masuk ranking.

### 5:00–6:00 — Searching manual

1. Pilih **`7`**, mode **`1`**, masukkan **`17`** → tampil detail ID 17.
2. Ulangi **`7`**, mode **`2`**, masukkan **`kulkas`** → tampil semua nama yang memuat “kulkas”
   (case-insensitive).
3. Jelaskan Linear Search manual, bukan `std::find`.

### 6:00–8:00 — CRUD linked list + Stack LIFO undo

Tambah record contoh:

1. Pilih **`1`**, lalu isi:
   - ID `31`, nama `Lampu LED Zona-31`, daya `10`, durasi `2`, frekuensi `1`,
     target `15`, realisasi `10`, hari `30`, tarif `1500`, seed `42`.
2. Pilih **`8`** → tampil stack (aksi ADD terbaru) → jawab **`y`** untuk undo.
3. Pilih **`7`** mode `1` ID `31` → tidak ditemukan (undo berhasil).
4. Jelaskan pointer/linked list: `Node* head_`, `next`, insert/update/delete by ID;
   stack manual berbasis `top_` menyimpan `before` untuk undo UPDATE/DELETE.

### 8:00–9:15 — Status DATA_INCOMPLETE / INVALID

1. Pilih **`1`**, ID `32`, nama `Uji Incomplete`, daya `100`, **durasi kosong (Enter)**,
   frekuensi `2`, target `20`, realisasi `10`, hari `30`, tarif `1500`, seed `42`
   → status `DATA_INCOMPLETE`.
2. Pilih **`1`**, ID `33`, nama `Uji Invalid`, daya `0`, durasi `2`, frekuensi `1`,
   target `20`, realisasi `10`, hari `30`, tarif `1500`, seed `42` → status `INVALID`.
3. Pilih **`5`** → ringkasan menunjukkan record incomplete/invalid tidak diskor 0 dan tidak masuk ranking.
4. Pilih **`10`** + Enter untuk memuat ulang dataset default 30 (data uji dibersihkan).

### 9:15–10:30 — Save/load dan call stack

1. Pilih **`9`** → Enter untuk simpan ke `data/dataset_saved.csv`.
2. Pilih **`10`** → Enter untuk muat ulang default; jelaskan muat bersifat transactional
   (file rusak tidak menimpa data aktif).
3. Call stack: saat menu **`6`**, alur nyata `showRanking → buildRanking → calculateScores`
   dan `selectionSortRanking`; bukti `ENTER/EXIT` ada di test tahap 05.

### 10:30–11:30 — Enam materi RPS + batasan + penutup

- Sorting manual, Searching manual, Pointer, Linked List manual, Stack LIFO manual, Call Stack:
  tunjukkan file/fungsi (lihat `docs/rps_mapping.md`).
- Opsional 30 detik: buka `web/index.html` untuk menunjukkan parity (7/7 vektor PASS),
  sambil menegaskan demo web bukan backend/eksekusi C++.
- Tutup dengan keterbatasan: 30 data sintetis, normalisasi bergantung dataset, bukan bukti empiris.
- Sebutkan `WEB_DEMO_URL.txt` berstatus `NOT VERIFIED` karena publikasi menunggu persetujuan eksplisit.

## Cadangan jika ada kendala

- Jika menu/save bermasalah: tunjukkan log `data/stage12_final_tests.log` dan `data/stage12_smoke.log`.
- Jika build lambat: gunakan binary yang sudah ada setelah memastikan source tidak berubah,
  atau jalankan test yang relevan.
- Jika web tidak bisa dibuka: tunjukkan `TEST_PARITY.md` dan log parity C++/web.
