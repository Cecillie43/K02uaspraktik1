# DATA DICTIONARY — Dataset Sintetis K02

Dataset: `data/dataset_synthetic.csv`
Kelompok: **K02 — Pemantauan dan Optimalisasi Konsumsi Energi**
Generator: `tools/generate_data.cpp` (C++17, standard library)
Jumlah record: **tepat 30**
Seed default: **42**
`data_origin`: **SYNTHETIC**
Status record pada dataset utama: **VALID** (semua 30)

> Seluruh record fiktif. Tidak ada identitas mahasiswa/warga/pelanggan nyata.
> Tarif dan parameter energi adalah **asumsi simulasi**, bukan tarif resmi/klaim empiris.
> Formula/bobot/rubrik adalah rancangan simulasi UAS, bukan rekomendasi teknis/kelistrikan.

---

## 1. Skema CSV

Header (12 kolom):
```
id,nama_peralatan,daya_watt,durasi_jam_per_hari,frekuensi_kali_per_hari,target_penghematan_persen,realisasi_penghematan_persen,hari_per_periode,tarif_rp_per_kwh,status,data_origin,seed
```

| Kolom | Tipe | Satuan | Rentang valid (aturan proyek) | Nilai pada dataset | Keterangan |
|---|---|---|---|---|---|
| `id` | integer | - | unik, positif | `1..30` | ID unik record |
| `nama_peralatan` | string | - | tidak kosong | `<Kategori> Zona-NN` | Nama fiktif, tanpa merek/identitas nyata |
| `daya_watt` | desimal (1) | Watt | `1..100000` | `5.0..5000.0` | Daya peralatan |
| `durasi_jam_per_hari` | desimal (2) | jam/hari | `0..24` | `1.00..24.00` | **Total** jam pemakaian per hari (semua sesi) |
| `frekuensi_kali_per_hari` | integer | kali/hari | `0..1000` | `1..6` | Jumlah sesi pemakaian per hari |
| `target_penghematan_persen` | desimal (1) | % | `0..100` | `5.0..41.0` | Target penghematan skenario |
| `realisasi_penghematan_persen` | desimal (1) | % | `0..100` | `0.0..95.0` | Realisasi penghematan skenario (bukan hasil pengukuran nyata) |
| `hari_per_periode` | integer | hari | tetap `30` | `30` | Asumsi 1 bulan = 30 hari |
| `tarif_rp_per_kwh` | desimal (2) | Rp/kWh | `>0` | `1500.00` | **Asumsi simulasi**, bukan tarif resmi |
| `status` | enum | - | `VALID`/`DATA_INCOMPLETE`/`INVALID` | `VALID` | Dataset utama hanya berisi record VALID |
| `data_origin` | enum | - | - | `SYNTHETIC` | Menandai data sintetis |
| `seed` | integer | - | - | `42` | Seed RNG default |

Catatan: `data_origin` dan `seed` diulang per baris agar setiap record self-contained/auditable.

### 1.1 Nilai turunan (tidak disimpan sebagai kolom)
Dihitung ulang oleh aplikasi (tahap implementasi), bukan bagian CSV:

| Besaran | Satuan | Formula |
|---|---|---|
| `baseline_kwh` | kWh/bulan | `daya_watt/1000 * durasi_jam_per_hari * hari_per_periode` |
| `energi_setelah_kwh` | kWh/bulan | `baseline_kwh * (1 - realisasi_penghematan_persen/100)` |
| `potensi_penghematan_kwh` | kWh/bulan | `max(0, baseline_kwh - energi_setelah_kwh)` |
| `kesenjangan_target` | % poin | `abs(target_penghematan_persen - realisasi_penghematan_persen)` |
| `biaya_energi_rp` | Rp/bulan | `energi_setelah_kwh * tarif_rp_per_kwh` |

**Frekuensi tidak dikalikan ke energi.** `durasi_jam_per_hari` sudah merupakan total jam per hari (semua sesi); `frekuensi_kali_per_hari` hanya dipakai untuk indikator M1 agar tidak terjadi hitung ganda.

---

## 2. Model pembangkitan (probabilistik & saling terhubung)

Generator memakai `std::mt19937` dengan seed (default `42`) dan distribusi standard library. Variabel tidak dibangkitkan sepenuhnya independen: ada variabel skenario laten yang memengaruhi beberapa kolom sekaligus.

### 2.1 Variabel laten
| Variabel laten | Distribusi | Peran |
|---|---|---|
| `kategori` | `discrete_distribution` berbobot | Menentukan basis daya, durasi, dan frekuensi |
| `intensitas_pemakaian` | 30% rendah (faktor `0.60`), 45% sedang (`1.00`), 25% tinggi (`1.35`) | Memengaruhi durasi, frekuensi, dan target |
| `efisiensi` | `U(0.80, 1.12)` | Menggeser daya dari basis kategori |
| `disiplin_hemat` | `U(0.55, 1.08)` | Menghubungkan target dengan realisasi |
| noise | `U(...)` kecil per komponen | Variasi realistis, bukan deterministik sempurna |

### 2.2 Bobot kategori peralatan
| Kategori | Bobot | Daya basis (W) | Durasi basis (jam/hari) | Frekuensi basis (kali/hari) |
|---|---:|---|---:|---:|
| Lampu LED | 3 | 5–20 | 6.0 | 2.0 |
| Kipas Angin | 2 | 30–70 | 6.0 | 2.0 |
| AC Split | 2 | 320–1200 | 6.0 | 2.0 |
| Kulkas | 2 | 80–220 | 21.0 | 1.0 |
| Televisi | 2 | 45–160 | 4.5 | 1.5 |
| Komputer Desktop | 2 | 140–480 | 7.0 | 1.0 |
| Dispenser | 1 | 230–520 | 5.0 | 3.0 |
| Mesin Cuci | 1 | 280–650 | 1.8 | 1.2 |
| Pompa Air | 1 | 220–780 | 1.5 | 2.0 |
| Rice Cooker | 1 | 300–720 | 1.6 | 1.4 |

### 2.3 Relasi antarvariabel (skenario, bukan kausalitas empiris)
1. **Daya** = `U(daya_min, daya_max) * efisiensi * noise`, di-clamp `[1, 100000]`, dibulatkan 1 desimal.
2. **Durasi** = `durasi_basis * intensitas * noise`, di-clamp `[0.5, 24]`, dibulatkan 2 desimal.
3. **Frekuensi** = `round(frekuensi_basis * noise * (1.25 - 0.25*intensitas))`, di-clamp `[1, 24]` — kecenderungan pemakaian durasi panjang memiliki sesi lebih sedikit.
4. **Target** = `8 + 20*intensitas + 4*clamp(loadProxy/5, 0, 1) + noise`, di-clamp `[5, 45]`, dengan `loadProxy = daya/1000 * durasi` — peralatan berdaya/durasi tinggi cenderung punya target hemat lebih tinggi.
5. **Realisasi** = `target * disiplin + noise`, di-clamp `[0, 100]` — berkorelasi dengan target, tetapi tidak selalu sama sehingga menimbulkan kesenjangan target bervariasi.

Korelasi di atas **dirancang untuk simulasi**; bukan bukti hubungan sebab-akibat di dunia nyata.

---

## 3. Edge case yang sengaja disisipkan (deterministik)

| ID | Nilai khusus | Tujuan uji |
|---|---|---|
| `23` & `24` | Seluruh nilai numerik identik (`541.6 W, 6.16 jam, 2 kali, target 31.0, realisasi 31.1`) | Uji **tie-break** ranking (S sama → M2 sama → ID ascending) |
| `26` | Kulkas, `durasi = 24.00` jam/hari, `daya = 180.0 W` | Uji **batas atas** durasi (pemakaian kontinu) |
| `27` | `realisasi = 0.0`% | Uji **batas bawah** potensi penghematan (potensi 0) |
| `28` | `realisasi = 95.0`% | Uji realisasi tinggi (potensi besar, gap bergantung target) |
| `29` | AC Split, `daya = 5000.0 W`, `durasi = 10.0`, `frekuensi = 6`, `target = 40.0`, `realisasi = 15.0` | Uji **high-load** ekstrem: baseline besar, biaya tinggi, potensi besar, gap lebar |
| `30` | Lampu LED, `daya = 5.0 W`, `durasi = 1.0`, `target = 5.0`, `realisasi = 5.0` | Uji peralatan kecil: konsumsi/biaya rendah |

Dataset utama tetap **30 record VALID**. Record `DATA_INCOMPLETE`/`INVALID` **tidak** dicampur di sini; fixture-nya disiapkan terpisah pada tahap pengujian.

---

## 4. Reproduksibilitas

Kompilasi:
```
g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o generate_data
```

Jalankan (seed default 42):
```
./generate_data
```

Seed alternatif (opsional):
```
./generate_data 123
```

Sifat: seed sama + algoritma sama = dataset sama. Dua kali eksekusi dengan seed 42 menghasilkan SHA-256 identik (lihat `data/generation.log` dan `PROGRESS.md`).

---

## 5. Asumsi

- 1 bulan = **30 hari** untuk perhitungan kWh/bulan dan biaya.
- Tarif `1500.00 Rp/kWh` adalah **parameter simulasi** yang dinyatakan eksplisit; bukan tarif resmi.
- `realisasi_penghematan_persen` adalah angka skenario, bukan pengukuran perangkat nyata.
- `frekuensi_kali_per_hari` = jumlah sesi/hari; **tidak** dikalikan ke energi (durasi sudah total jam/hari).
- Kategori peralatan bersifat generik (tanpa merek/model nyata).
- Nilai dibulatkan saat disimpan (daya 1 desimal, durasi 2 desimal, persentase 1 desimal); perhitungan skor dilakukan dari nilai tersimpan tersebut dan tidak dibulatkan sebelum agregasi.
- Dataset utama hanya berisi record `VALID`; record tidak lengkap/invalid diuji terpisah.

---

## 6. Keterbatasan

- Data **sepenuhnya sintetis**; distribusi dan korelasi dirancang, bukan hasil survei/pengukuran.
- Tidak cocok untuk klaim penghematan energi nyata, diagnosis, atau rekomendasi teknis.
- Skala terbatas pada peralatan rumah tangga/kantor kecil; tidak mencakup industri.
- Hanya 30 record; tidak representatif untuk analisis statistik populasi.
- Normalisasi min–maks bergantung pada komposisi dataset ini; skor tidak boleh dibandingkan lintas dataset/kelompok tanpa normalisasi ulang.
- Perubahan seed akan mengubah nilai; hasil hanya reproducible untuk seed + algoritma yang sama.

---

## 7. Bukti validasi (ringkas)

- Generator memvalidasi: tepat 30 record, ID unik, semua nilai dalam rentang, 12 kolom konsisten saat dibaca ulang → `VALIDATION: PASS`.
- File: 31 baris total (1 header + 30 data).
- Pemeriksaan independen: `rows=30`, `unique_ids=30`, `fields=12`, seluruh `status=VALID`, `data_origin=SYNTHETIC`, `seed=42`.
- Reproduksibilitas: hash file identik pada dua eksekusi seed 42.
