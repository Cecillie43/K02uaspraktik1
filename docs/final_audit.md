# Audit Akhir — K02 (Tahap 12)

Tanggal: 2026-12-14
Lingkungan: GitHub Codespaces (Linux), `g++` C++17, Node.js hanya untuk uji parity web.
Model AI: Big Pickle via OpenCode (tidak ada pergantian provider).

> Audit ini memeriksa repository lokal. Audit **tidak** melakukan commit/push/publikasi karena
> belum ada persetujuan eksplisit. Hasil di bawah adalah bukti aktual, bukan klaim.

## 1. Build dan test final

| Uji | Hasil | Bukti |
|---|---|---|
| Build aplikasi `k02_app` | PASS, exit 0 | `data/stage12_final_build.log` |
| Build stage 04–11 + parity | PASS, exit 0 | `data/stage12_final_build.log` |
| Stage 04 | PASS, 80 check, failures=0 | `data/stage12_final_tests.log` |
| Stage 05 | PASS, 26 check, failures=0 | idem |
| Stage 06 | PASS, 49 check, failures=0 | idem |
| Stage 07 | PASS, 65 check, failures=0 | idem |
| Stage 08 | PASS, 75 check, failures=0 | idem |
| Stage 09 | PASS, 79 check, failures=0 | idem |
| Stage 10 | PASS, 189 check, failures=0 | idem |
| Stage 11 | PASS, 45 check, failures=0 | idem |
| ASan/UBSan stage 10 | PASS, tanpa leak/UB | `data/stage10_test_asan.log` |
| ASan/UBSan stage 11 | PASS, tanpa leak/UB | `data/stage11_validation_asan.log` |
| Smoke menu (load → skor → ranking → search → exit) | PASS, exit 0 | `data/stage12_smoke.log` |
| Parity C++ vs web, 7 vektor | PASS, output identik | `data/stage12_parity_cpp.log`, `data/stage12_parity_web.log`, `TEST_PARITY.md` |

Tidak ada hasil yang diklaim tanpa eksekusi. Web deployment: **NOT RUN**.

## 2. Audit batasan STL terlarang

Perintah:

```bash
grep -rnE "std::(sort|find|list|stack)|<algorithm>|<list>|<stack>" src tests
```

Hasil: **NONE** (tidak ditemukan). Implementasi manual:

- Sorting: `selectionSortRanking` (Selection Sort, swap record).
- Searching: `linearSearchById` / `linearSearchByName`.
- Linked list: `LinkedList` + `Node*`.
- Stack: `ActionStack` berbasis pointer `top_`.

Web juga tidak memakai `Array.prototype.sort` untuk ranking (Selection Sort manual di `web/app.js`).

## 3. Audit keamanan: secret, kredensial, data pribadi

Perintah (ringkas):

```bash
grep -rInE "ghp_|github_pat_|AKIA[0-9A-Z]{16}|-----BEGIN (RSA|OPENSSH|EC|PGP) PRIVATE KEY|password[[:space:]]*=|passwd[[:space:]]*=|api[_-]?key[[:space:]]*=|secret[[:space:]]*=|token[[:space:]]*=" --exclude-dir=.git --exclude='*.log' .
grep -rInE "[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}|\+62[0-9]{8,}" --exclude-dir=.git --exclude='*.log' .
find . -path ./.git -prune -o -type f \( -name '.env' -o -name '.env.*' -o -name '*.pem' -o -name '*.key' -o -name 'id_rsa*' -o -name 'credentials*' -o -name 'secrets*' \) -print
```

Hasil:

- Pola secret/kredensial: **NONE**.
- Pola email/nomor telepon nyata: **NONE**.
- File `.env`/private key/credentials: **tidak ada**.
- Dataset 30 record sintetis (`data_origin=SYNTHETIC`, seed 42), nama fiktif `<Kategori> Zona-NN`.
- `gh auth status` menunjukkan akun Codespaces terautentikasi, tetapi **tidak ada token/password
  yang disalin, dicetak, atau disimpan** ke repository/dokumen.

Batasan audit: pemindaian berbasis pola tidak menjamin 100%; tetap perlu pemeriksaan manusia
sebelum publikasi. Tidak ada data pribadi nyata yang sengaja dimasukkan.

## 4. Audit full-online/free-tier dan dependensi

- Implementasi utama hanya C++17 + standard library; tidak ada library eksternal berbayar.
- Demo web memakai HTML/CSS/JavaScript murni tanpa CDN, `fetch`, atau backend.
  Pemeriksaan `grep` referensi eksternal di `web/`: **NONE**.
- Node.js dipakai hanya sebagai alat uji parity lokal (`tools/parity_check.mjs`), bukan
  implementasi/generator/validator utama.
- Tidak ada database/hosting/API berbayar yang ditambahkan.
- Tidak ada indikasi biaya baru. Jika Codespaces/GitHub Pages meminta upgrade/billing/kuota habis:
  FULL STOP, jangan aktifkan pembayaran.

## 5. Status publikasi dan URL demo

- Remote repository terdeteksi (`origin https://github.com/Cecillie43/K02uaspraktik1`).
- Persetujuan eksplisit untuk publikasi: **BELUM ADA**.
- `git push`, pengubahan visibility, dan aktivasi GitHub Pages: **TIDAK DILAKUKAN**.
- `WEB_DEMO_URL.txt`: **NOT VERIFIED** (tanpa URL palsu); deploy **NOT RUN**.
- Status: **PUBLISH_BLOCKED** sampai mahasiswa memberikan persetujuan eksplisit dan audit
  publikasi akhir selesai.
- Demo web tetap dapat dicoba lokal dengan membuka `web/index.html` (tanpa server/backend).

## 6. Keterbatasan dan sisa risiko

- Data 30 record sintetis; tidak representatif untuk klaim empiris/statistik populasi.
- Normalisasi min–maks bergantung dataset; skor tidak untuk dibandingkan lintas dataset.
- Parity web diuji pada fungsi murni (7 vektor), bukan rendering DOM/browser.
- Repository secara historis memuat beberapa binary build; binary bukan source dan tidak
  mencerminkan logika algoritma. Jangan mengirim binary baru tanpa kebutuhan.
- Audit keamanan berbasis pola; sebelum push/publikasi wajib audit ulang oleh pemilik repository.

## 7. Kesimpulan audit

- Build dan seluruh test final: **PASS**.
- Larangan STL terlarang: **PASS** (tidak ditemukan).
- Secret/data pribadi nyata: **tidak ditemukan**.
- Full gratis/tanpa dependensi berbayar: **PASS** (sesuai pemeriksaan lokal).
- Publikasi: **BLOCKED** menunggu persetujuan eksplisit; tidak ada URL yang diklaim aktif.
