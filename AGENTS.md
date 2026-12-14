# AGENTS.md — Aturan Kerja OpenCode (K02 UAS Praktik 1)

## 1. Provider/Model (WAJIB)
- Satu-satunya AI: **Big Pickle melalui OpenCode**.
- Dilarang ganti/menawarkan/fallback ke model/provider lain.
- Jika Big Pickle limit/rate limit/tidak tersedia/minta upgrade/pembayaran/API key berbayar/akses gratis tidak jelas: **FULL STOP**.
- Saat FULL STOP: jangan retry berulang, jangan auto-switch, jangan buat akun baru, jangan aktifkan billing, jangan masukkan kartu.
- Simpan progres lokal, catat di `PROGRESS.md`, laporkan ke pengguna. Lanjut hanya jika pengguna minta eksplisit dan Big Pickle gratis tersedia.

## 2. Biaya & Platform
- Full online, full gratis: GitHub repo + Codespaces + OpenCode.
- Jangan pakai layanan berbayar/API berbayar/database berbayar/kartu kredit.
- Codespaces hanya kuota gratis; jika habis/indikasi biaya: FULL STOP.

## 3. Batas Teknis Proyek
- Implementasi utama: **C++17**, compiler `g++`, standard library.
- Python bukan implementasi/generator/validator utama.
- Data sintetis: tepat **30 record fiktif**. Seed default `42`; seed+algoritma sama = reproducible.
- Dilarang: `std::sort` (ganti sorting manual), `std::find` (ganti searching manual), `std::list` (ganti linked list), `std::stack` (ganti stack).
- 6 materi wajib terintegrasi bermakna: Sorting manual (Selection Sort), Searching manual (Linear Search), Pointer, Linked List manual, Stack LIFO manual, Call Stack fungsi bertingkat.
- Simpan presisi internal; tampilkan skor 2 desimal. Jangan bulatkan indikator sebelum agregasi.
- Status data: `VALID`, `DATA_INCOMPLETE`, `INVALID`. Kosong/tidak diketahui = `DATA_INCOMPLETE` (bukan skor 0). Di luar rentang = `INVALID`. Invalid/incomplete tidak masuk ranking.
- `max==min` => skor 50 untuk indikator tersebut + jelaskan.
- Formula/bobot/rubrik = rancangan simulasi UAS; bukan kebijakan resmi/standar keselamatan/diagnosis/rekomendasi klinis/agronomi/bukti empiris.

## 4. Cara Kerja Per Tahap
- Kerjakan **satu prompt per tahap** sesuai urutan 01-12.
- Baca file proyek relevan sebelum mengubah. Jangan timpa pekerjaan tanpa memeriksa.
- Jangan mulai coding fitur sebelum tahap yang mengizinkannya.
- Jangan cetak seluruh dataset/source di percakapan; baca seperlunya.
- Ubah hanya file yang diperlukan.
- Setelah tahap selesai: laporkan file dibuat/diubah, perintah dijalankan, hasil aktual (PASS/FAIL/NOT RUN), masalah belum selesai; update `PROGRESS.md`.

## 5. Integritas Bukti
- Jangan klaim build/test berhasil jika belum dijalankan.
- Catat hasil sebagai `PASS`, `FAIL`, atau `NOT RUN` dengan bukti/perintah.
- Jangan mengarang URL demo; `WEB_DEMO_URL.txt` hanya berisi URL yang benar-benar aktif dan diuji tanpa login.

## 6. Keamanan & Publikasi
- Jangan taruh token/password/API key/secret/kredensial di source/config/README/commit/repo.
- Dataset wajib sintetis; tidak ada identitas nyata.
- Sebelum `git push`/publikasi Pages: perlu persetujuan eksplisit mahasiswa bahwa repo boleh publik.
- Jangan ubah visibility/permission/billing tanpa kewenangan. Jika belum izin: jangan push/public, catat `PUBLISH_BLOCKED`.
- GitHub Pages hanya skema gratis; jika minta bayar/upgrade: FULL STOP.

## 7. Gaya Perubahan
- Kecil, modular, mudah diuji.
- Jangan tambah komentar berlebihan/klaim berlebihan.
- Ikuti konvensi yang sudah ada di repo.
