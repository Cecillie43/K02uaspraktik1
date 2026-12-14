# Metode M2 — Optimalisasi Konsumsi Energi (K02)

Dokumen tahap 07. Modul **M2-Optimalisasi**. Implementasi C++17 di `src/scoring.h` / `src/scoring.cpp`.

## 1. Tujuan
M2 mengukur potensi optimalisasi energi peralatan: seberapa besar potensi penghematan, seberapa dekat realisasi terhadap target, dan berapa biaya energi skenario. Skor lebih tinggi berarti kondisi optimalisasi lebih baik.

## 2. Indikator, bobot, satuan, arah

| Indikator | Sumber/turunan | Bobot | Satuan | Arah | Fungsi |
|---|---|---:|---|---|---|
| Potensi penghematan energi | `baseline - setelah` (clamp >=0) | 40% | kWh/bulan | BENEFIT | `scorePotensiPenghematanKwh()` |
| Kesenjangan terhadap target penghematan | `abs(target - realisasi)` | 35% | % poin | COST | `scoreKesenjanganTargetPersen()` |
| Biaya energi | `energi_setelah * tarif` | 25% | Rp/bulan | COST | `scoreBiayaEnergiRp()` |

Total bobot = 40 + 35 + 25 = **100%**.

## 3. Rumus turunan (dari variabel sumber)

Parameter simulasi (eksplisit, bukan tarif resmi): `hari_per_periode = 30`, `tarif_rp_per_kwh = 1500.0` (default; dapat diubah sebagai parameter).

```text
baseline_kwh       = (daya_watt / 1000) * durasi_jam_per_hari * hari_per_periode
energi_setelah_kwh = baseline_kwh * (1 - realisasi_penghematan_persen / 100)
potensi_kwh        = max(0, baseline_kwh - energi_setelah_kwh)
kesenjangan_pp     = abs(target_penghematan_persen - realisasi_penghematan_persen)
biaya_rp           = energi_setelah_kwh * tarif_rp_per_kwh
```

Catatan satuan/definisi:
- `daya_watt` (W), `durasi_jam_per_hari` (jam/hari total, semua sesi), `hari_per_periode` (hari) => `baseline_kwh` (kWh/bulan).
- `realisasi_penghematan_persen` (%) adalah angka skenario (bukan pengukuran nyata).
- `potensi_kwh` tidak negatif (clamp 0) sesuai spesifikasi.
- `kesenjangan_pp` adalah nilai absolut selisih (% poin).
- **Frekuensi tidak dikalikan** ke energi untuk mencegah hitung ganda (durasi sudah total jam/hari); frekuensi dipakai di M1.

## 4. Normalisasi

BENEFIT (potensi):
```text
jika max == min: skor = 50
else: skor = 100 * (x - min) / (max - min)
```

COST (gap, biaya):
```text
jika max == min: skor = 50
else: skor = 100 * (max - x) / (max - min)
```

Min/max dihitung dari record **VALID** saja dalam dataset/skenario yang sama.

## 5. Agregasi M2

```text
M2 = (0.40 * skor_potensi) + (0.35 * skor_gap) + (0.25 * skor_biaya)
```

Presisi internal `double`; tampilan 2 desimal.

## 6. Contoh hitung manual

Dataset kecil (3 record VALID, hari=30, tarif=1500):

| ID | Daya | Durasi | Target% | Realisasi% |
|---|---:|---:|---:|---:|
| A | 1000 W | 10 h | 20 | 20 |
| B | 1000 W | 10 h | 20 | 0 |
| C | 1000 W | 10 h | 20 | 10 |

Turunan:
- A: baseline=1000/1000*10*30=300 kWh; setelah=300*(1-0.20)=240; potensi=60; gap=|20-20|=0; biaya=240*1500=360000
- B: baseline=300; setelah=300; potensi=0; gap=|20-0|=20; biaya=300*1500=450000
- C: baseline=300; setelah=270; potensi=30; gap=|20-10|=10; biaya=270*1500=405000

Min/max: potensi 0..60, gap 0..20, biaya 360000..450000.

Skor:
- A: potensi=100*(60-0)/(60-0)=100 (BENEFIT), gap=100*(20-0)/(20-0)=100 (COST, gap 0 terbaik), biaya=100*(450000-360000)/(90000)=100 => M2=100
- B: potensi=0, gap=0, biaya=0 => M2=0
- C: potensi=50, gap=50, biaya=50 => M2=50

Hasil: M2 = 0.40*skor_potensi + 0.35*skor_gap + 0.25*skor_biaya.

Contoh dataset aktual (seed 42, ID28 Kulkas Zona-28):
- daya 70.3 W, durasi 13.08 jam/hari, target 17.4%, realisasi 95%, hari 30, tarif 1500
- baseline = 70.3/1000*13.08*30 = 27.58572 kWh
- potensi = 27.58572*0.95 = 26.206434 kWh
- gap = |17.4-95.0| = 77.6 % poin
- biaya = 27.58572*0.05*1500 = 2068.929 Rp/bulan

## 7. Aturan data

- `DATA_INCOMPLETE`/`INVALID` tidak dihitung (tidak diberi skor 0, tidak masuk min/max/ranking).
- Potensi negatif dicegah dengan clamp `max(0, ...)`.
- Tarif/biaya adalah parameter simulasi eksplisit, bukan tarif resmi.
- `max==min` => skor 50 + catatan.

## 8. Lokasi fungsi

- Turunan: `computeBaselineKwh`, `computeEnergiSetelahKwh`, `computePotensiPenghematanKwh`, `computeKesenjanganTargetPersen`, `computeBiayaEnergiRp` (`src/scoring.cpp`).
- Konversi per indikator: `scorePotensiPenghematanKwh` (BENEFIT), `scoreKesenjanganTargetPersen` (COST), `scoreBiayaEnergiRp` (COST).
- Agregasi: `aggregateM2` (40/35/25).
- Pipeline: `calculateM2`, dipakai juga oleh `calculateScores`.

## 9. Uji

File: `tests/stage07_test.cpp`. Log: `data/stage07_test.log`.

Cakupan: turunan (baseline/setelah/potensi/gap/biaya, clamp potensi), konversi min/maks/tengah/max==min, agregasi manual 63.0 dan bobot 100%, dataset kecil A/B/C (100/0/50), data kosong, campuran incomplete/invalid (NaN), dataset aktual 30 record (ID27 potensi 0, ID28 manual, ID29 biaya besar, range 0-100).

Hasil: **PASS** (`SUMMARY checks=65 failures=0`).

## 10. Asumsi dan keterbatasan

- Tarif 1500 Rp/kWh adalah asumsi simulasi, bukan tarif PLN/resmi.
- Realisasi penghematan adalah skenario, bukan hasil pengukuran.
- Durasi = total jam/hari (semua sesi); frekuensi tidak dikalikan ke energi.
- Normalisasi relatif terhadap dataset VALID skenario yang sama.
- Hasil bukan rekomendasi teknis/kelistrikan/klaim empiris.
