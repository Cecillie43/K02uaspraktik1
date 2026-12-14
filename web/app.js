const DATASET_CSV = `id,nama_peralatan,daya_watt,durasi_jam_per_hari,frekuensi_kali_per_hari,target_penghematan_persen,realisasi_penghematan_persen,hari_per_periode,tarif_rp_per_kwh,status,data_origin,seed
1,Dispenser Zona-01,388.0,2.64,3,19.8,14.2,30,1500.00,VALID,SYNTHETIC,42
2,Lampu LED Zona-02,18.6,6.21,2,24.2,13.9,30,1500.00,VALID,SYNTHETIC,42
3,AC Split Zona-03,408.7,3.73,2,26.1,25.1,30,1500.00,VALID,SYNTHETIC,42
4,Komputer Desktop Zona-04,302.0,6.76,1,27.7,21.0,30,1500.00,VALID,SYNTHETIC,42
5,Televisi Zona-05,54.6,6.54,1,33.2,22.6,30,1500.00,VALID,SYNTHETIC,42
6,Mesin Cuci Zona-06,573.8,1.71,1,29.5,35.4,30,1500.00,VALID,SYNTHETIC,42
7,Komputer Desktop Zona-07,389.9,6.53,1,27.5,14.4,30,1500.00,VALID,SYNTHETIC,42
8,AC Split Zona-08,692.3,3.91,2,26.5,28.7,30,1500.00,VALID,SYNTHETIC,42
9,Mesin Cuci Zona-09,421.1,1.89,1,27.1,21.6,30,1500.00,VALID,SYNTHETIC,42
10,Rice Cooker Zona-10,386.9,1.86,1,32.6,21.9,30,1500.00,VALID,SYNTHETIC,42
11,Pompa Air Zona-11,309.3,1.55,2,26.2,28.7,30,1500.00,VALID,SYNTHETIC,42
12,Komputer Desktop Zona-12,165.1,9.33,1,36.0,34.5,30,1500.00,VALID,SYNTHETIC,42
13,Lampu LED Zona-13,14.9,5.10,2,26.8,17.5,30,1500.00,VALID,SYNTHETIC,42
14,Kulkas Zona-14,84.7,19.23,1,28.9,13.9,30,1500.00,VALID,SYNTHETIC,42
15,Kipas Angin Zona-15,64.3,5.58,2,28.0,14.0,30,1500.00,VALID,SYNTHETIC,42
16,Televisi Zona-16,103.7,4.63,1,27.7,22.4,30,1500.00,VALID,SYNTHETIC,42
17,Kulkas Zona-17,194.8,24.00,1,41.0,39.1,30,1500.00,VALID,SYNTHETIC,42
18,Kipas Angin Zona-18,34.2,6.79,2,28.8,30.7,30,1500.00,VALID,SYNTHETIC,42
19,Komputer Desktop Zona-19,224.3,3.79,1,21.3,20.6,30,1500.00,VALID,SYNTHETIC,42
20,Rice Cooker Zona-20,409.3,1.70,2,32.3,29.3,30,1500.00,VALID,SYNTHETIC,42
21,Mesin Cuci Zona-21,546.6,2.34,1,40.8,26.2,30,1500.00,VALID,SYNTHETIC,42
22,Kulkas Zona-22,83.3,20.96,1,28.7,29.8,30,1500.00,VALID,SYNTHETIC,42
23,AC Split Zona-23,541.6,6.16,2,31.0,31.1,30,1500.00,VALID,SYNTHETIC,42
24,AC Split Zona-24,541.6,6.16,2,31.0,31.1,30,1500.00,VALID,SYNTHETIC,42
25,Kulkas Zona-25,248.3,11.96,1,23.5,20.0,30,1500.00,VALID,SYNTHETIC,42
26,Kulkas Zona-26,180.0,24.00,2,26.0,11.8,30,1500.00,VALID,SYNTHETIC,42
27,Komputer Desktop Zona-27,206.5,7.73,1,31.7,0.0,30,1500.00,VALID,SYNTHETIC,42
28,Kulkas Zona-28,70.3,13.08,1,17.4,95.0,30,1500.00,VALID,SYNTHETIC,42
29,AC Split Zona-29,5000.0,10.00,6,40.0,15.0,30,1500.00,VALID,SYNTHETIC,42
30,Lampu LED Zona-30,5.0,1.00,2,5.0,5.0,30,1500.00,VALID,SYNTHETIC,42`;

const WEIGHTS = {
  m1: { daya: 0.35, durasi: 0.40, frekuensi: 0.25 },
  m2: { potensi: 0.40, gap: 0.35, biaya: 0.25 },
  finalM1: 0.50,
  finalM2: 0.50,
};

const NUMERIC_FIELDS = [
  ['dayaWatt', 'daya_watt'],
  ['durasiJamPerHari', 'durasi_jam_per_hari'],
  ['frekuensiKaliPerHari', 'frekuensi_kali_per_hari'],
  ['targetPenghematanPersen', 'target_penghematan_persen'],
  ['realisasiPenghematanPersen', 'realisasi_penghematan_persen'],
  ['tarifRpPerKwh', 'tarif_rp_per_kwh'],
];

function toNumber(text) {
  const trimmed = String(text).trim();
  if (trimmed === '') {
    return NaN;
  }
  const value = Number(trimmed);
  return Number.isFinite(value) ? value : NaN;
}

function toInt(text, blankValue) {
  const trimmed = String(text).trim();
  if (trimmed === '') {
    return blankValue;
  }
  const value = Number(trimmed);
  if (!Number.isInteger(value)) {
    return NaN;
  }
  return value;
}

function parseCsv(csv) {
  const lines = csv.split(/\r?\n/).filter((line) => line.trim() !== '');
  const rows = [];
  for (let i = 1; i < lines.length; i += 1) {
    const fields = lines[i].split(',');
    if (fields.length !== 12) {
      continue;
    }
    rows.push({
      id: fields[0].trim(),
      nama: fields[1].trim(),
      dayaWatt: toNumber(fields[2]),
      durasiJamPerHari: toNumber(fields[3]),
      frekuensiKaliPerHari: toNumber(fields[4]),
      targetPenghematanPersen: toNumber(fields[5]),
      realisasiPenghematanPersen: toNumber(fields[6]),
      hariPerPeriode: toInt(fields[7], -1),
      tarifRpPerKwh: toNumber(fields[8]),
      statusCsv: fields[9].trim(),
      dataOrigin: fields[10].trim(),
      seed: toInt(fields[11], -1),
    });
  }
  return rows;
}

function validateRecord(record) {
  if (!record.id) {
    return { status: 'DATA_INCOMPLETE', reason: 'id kosong' };
  }
  if (!record.nama) {
    return { status: 'DATA_INCOMPLETE', reason: 'nama_peralatan kosong' };
  }
  if (!record.dataOrigin) {
    return { status: 'DATA_INCOMPLETE', reason: 'data_origin kosong' };
  }
  if (record.hariPerPeriode < 0) {
    return { status: 'DATA_INCOMPLETE', reason: 'hari_per_periode tidak diketahui' };
  }
  if (record.seed < 0) {
    return { status: 'DATA_INCOMPLETE', reason: 'seed tidak diketahui' };
  }
  for (let i = 0; i < NUMERIC_FIELDS.length; i += 1) {
    const key = NUMERIC_FIELDS[i][0];
    if (Number.isNaN(record[key])) {
      return { status: 'DATA_INCOMPLETE', reason: NUMERIC_FIELDS[i][1] + ' tidak diketahui' };
    }
  }
  for (let i = 0; i < NUMERIC_FIELDS.length; i += 1) {
    const key = NUMERIC_FIELDS[i][0];
    if (!Number.isFinite(record[key])) {
      return { status: 'INVALID', reason: NUMERIC_FIELDS[i][1] + ' bukan angka valid' };
    }
  }
  if (record.dayaWatt < 1.0 || record.dayaWatt > 100000.0) {
    return { status: 'INVALID', reason: 'daya_watt di luar rentang 1..100000' };
  }
  if (record.durasiJamPerHari < 0.0 || record.durasiJamPerHari > 24.0) {
    return { status: 'INVALID', reason: 'durasi_jam_per_hari di luar rentang 0..24' };
  }
  if (record.frekuensiKaliPerHari < 0.0 || record.frekuensiKaliPerHari > 1000.0) {
    return { status: 'INVALID', reason: 'frekuensi_kali_per_hari di luar rentang 0..1000' };
  }
  if (record.targetPenghematanPersen < 0.0 || record.targetPenghematanPersen > 100.0) {
    return { status: 'INVALID', reason: 'target_penghematan_persen di luar rentang 0..100' };
  }
  if (record.realisasiPenghematanPersen < 0.0 || record.realisasiPenghematanPersen > 100.0) {
    return { status: 'INVALID', reason: 'realisasi_penghematan_persen di luar rentang 0..100' };
  }
  if (record.hariPerPeriode < 1 || record.hariPerPeriode > 366) {
    return { status: 'INVALID', reason: 'hari_per_periode di luar rentang 1..366' };
  }
  if (record.tarifRpPerKwh <= 0.0) {
    return { status: 'INVALID', reason: 'tarif_rp_per_kwh harus positif' };
  }
  if (record.dataOrigin !== 'SYNTHETIC') {
    return { status: 'INVALID', reason: 'data_origin harus SYNTHETIC' };
  }
  return { status: 'VALID', reason: '' };
}

function minMaxOf(values) {
  if (values.length === 0) {
    return { min: 0, max: 0 };
  }
  let min = values[0];
  let max = values[0];
  for (let i = 1; i < values.length; i += 1) {
    if (values[i] < min) {
      min = values[i];
    }
    if (values[i] > max) {
      max = values[i];
    }
  }
  return { min, max };
}

function costScore(x, mm) {
  if (mm.max === mm.min) {
    return 50.0;
  }
  return (100.0 * (mm.max - x)) / (mm.max - mm.min);
}

function benefitScore(x, mm) {
  if (mm.max === mm.min) {
    return 50.0;
  }
  return (100.0 * (x - mm.min)) / (mm.max - mm.min);
}

function computeScores(records) {
  const scored = records.map((record) => Object.assign({}, record));
  const valid = [];
  let incompleteCount = 0;
  let invalidCount = 0;
  for (let i = 0; i < scored.length; i += 1) {
    const result = validateRecord(scored[i]);
    scored[i].status = result.status;
    scored[i].alasan = result.reason;
    if (result.status === 'VALID') {
      valid.push(scored[i]);
      const baseline = (scored[i].dayaWatt / 1000.0) * scored[i].durasiJamPerHari
        * scored[i].hariPerPeriode;
      const setelah = baseline * (1.0 - scored[i].realisasiPenghematanPersen / 100.0);
      scored[i].potensiPenghematanKwh = Math.max(0.0, baseline - setelah);
      scored[i].kesenjanganTargetPersen = Math.abs(
        scored[i].targetPenghematanPersen - scored[i].realisasiPenghematanPersen,
      );
      scored[i].biayaEnergiRp = setelah * scored[i].tarifRpPerKwh;
    } else if (result.status === 'DATA_INCOMPLETE') {
      incompleteCount += 1;
    } else {
      invalidCount += 1;
    }
  }

  if (valid.length === 0) {
    return { records: scored, validCount: 0, incompleteCount, invalidCount };
  }

  const mmDaya = minMaxOf(valid.map((r) => r.dayaWatt));
  const mmDurasi = minMaxOf(valid.map((r) => r.durasiJamPerHari));
  const mmFrekuensi = minMaxOf(valid.map((r) => r.frekuensiKaliPerHari));
  const mmPotensi = minMaxOf(valid.map((r) => r.potensiPenghematanKwh));
  const mmGap = minMaxOf(valid.map((r) => r.kesenjanganTargetPersen));
  const mmBiaya = minMaxOf(valid.map((r) => r.biayaEnergiRp));

  for (let i = 0; i < valid.length; i += 1) {
    const r = valid[i];
    r.skorDaya = costScore(r.dayaWatt, mmDaya);
    r.skorDurasi = costScore(r.durasiJamPerHari, mmDurasi);
    r.skorFrekuensi = costScore(r.frekuensiKaliPerHari, mmFrekuensi);
    r.skorPotensi = benefitScore(r.potensiPenghematanKwh, mmPotensi);
    r.skorGap = costScore(r.kesenjanganTargetPersen, mmGap);
    r.skorBiaya = costScore(r.biayaEnergiRp, mmBiaya);
    r.m1 = WEIGHTS.m1.daya * r.skorDaya + WEIGHTS.m1.durasi * r.skorDurasi
      + WEIGHTS.m1.frekuensi * r.skorFrekuensi;
    r.m2 = WEIGHTS.m2.potensi * r.skorPotensi + WEIGHTS.m2.gap * r.skorGap
      + WEIGHTS.m2.biaya * r.skorBiaya;
    r.skorAkhir = WEIGHTS.finalM1 * r.m1 + WEIGHTS.finalM2 * r.m2;
  }

  return {
    records: scored,
    validCount: valid.length,
    incompleteCount,
    invalidCount,
  };
}

function numericId(id) {
  if (!/^\d+$/.test(id)) {
    return null;
  }
  return parseInt(id, 10);
}

function morePriority(a, b) {
  if (a.skorAkhir !== b.skorAkhir) {
    return a.skorAkhir > b.skorAkhir;
  }
  if (a.m1 !== b.m1) {
    return a.m1 > b.m1;
  }
  const idA = numericId(a.id);
  const idB = numericId(b.id);
  if (idA !== null && idB !== null) {
    return idA < idB;
  }
  return a.id < b.id;
}

function rankRecords(records) {
  const ranking = records.filter((r) => r.status === 'VALID');
  const n = ranking.length;
  for (let i = 0; i < n - 1; i += 1) {
    let best = i;
    for (let j = i + 1; j < n; j += 1) {
      if (morePriority(ranking[j], ranking[best])) {
        best = j;
      }
    }
    if (best !== i) {
      const temp = ranking[i];
      ranking[i] = ranking[best];
      ranking[best] = temp;
    }
  }
  return ranking;
}

function format2(value) {
  if (!Number.isFinite(value)) {
    return '-';
  }
  return value.toFixed(2);
}

function format6(value) {
  if (!Number.isFinite(value)) {
    return 'NaN';
  }
  return value.toFixed(6);
}

function categoryForScore(s) {
  if (s >= 80.0) {
    return 'Sangat Baik';
  }
  if (s >= 65.0) {
    return 'Baik';
  }
  if (s >= 50.0) {
    return 'Cukup';
  }
  return 'Perlu Optimalisasi';
}

function searchRecords(records, mode, key) {
  const needle = String(key).toLowerCase();
  if (mode === 'id') {
    return records.filter((r) => r.id === String(key));
  }
  return records.filter((r) => r.nama.toLowerCase().includes(needle));
}

function escapeHtml(text) {
  return String(text)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#39;');
}

if (typeof document !== 'undefined') {
  const state = {
    baseRecords: parseCsv(DATASET_CSV),
    workingRecords: [],
    scoredRecords: [],
    ranking: [],
    searchMode: 'all',
    searchKey: '',
    lastResult: null,
  };

  function resetData() {
    state.workingRecords = state.baseRecords.map((r) => Object.assign({}, r));
    state.lastResult = computeScores(state.workingRecords);
    state.scoredRecords = state.lastResult.records;
    state.ranking = rankRecords(state.scoredRecords);
  }

  function statusBadge(status) {
    const cls = status === 'VALID' ? 'badge-valid'
      : status === 'DATA_INCOMPLETE' ? 'badge-incomplete' : 'badge-invalid';
    return `<span class="badge ${cls}">${status}</span>`;
  }

  function renderSummary() {
    const el = document.getElementById('summary');
    const last = state.lastResult;
    el.innerHTML = `
      <div class="metric"><span class="metric-value">${last.validCount}</span><span class="metric-label">VALID</span></div>
      <div class="metric"><span class="metric-value">${last.incompleteCount}</span><span class="metric-label">DATA_INCOMPLETE</span></div>
      <div class="metric"><span class="metric-value">${last.invalidCount}</span><span class="metric-label">INVALID</span></div>
      <div class="metric"><span class="metric-value">${state.ranking.length}</span><span class="metric-label">Masuk ranking</span></div>`;
  }

  function renderTable() {
    const tbody = document.getElementById('data-body');
    const rows = state.scoredRecords;
    tbody.innerHTML = rows.map((r) => {
      const scores = r.status === 'VALID'
        ? `<td>${format2(r.m1)}</td><td>${format2(r.m2)}</td><td>${format2(r.skorAkhir)}</td>`
        : '<td>-</td><td>-</td><td>-</td>';
      return `<tr>
        <td>${escapeHtml(r.id)}</td>
        <td>${escapeHtml(r.nama)}</td>
        <td>${format2(r.dayaWatt)}</td>
        <td>${format2(r.durasiJamPerHari)}</td>
        <td>${format2(r.frekuensiKaliPerHari)}</td>
        <td>${format2(r.targetPenghematanPersen)}</td>
        <td>${format2(r.realisasiPenghematanPersen)}</td>
        <td>${statusBadge(r.status)}</td>
        ${scores}
      </tr>`;
    }).join('');
  }

  function renderRanking() {
    const list = document.getElementById('ranking-list');
    if (state.ranking.length === 0) {
      list.innerHTML = '<li>Belum ada record VALID.</li>';
      return;
    }
    list.innerHTML = state.ranking.slice(0, 10).map((r, index) => `
      <li>
        <span class="rank-number">#${index + 1}</span>
        <span class="rank-id">ID ${escapeHtml(r.id)}</span>
        <span class="rank-name">${escapeHtml(r.nama)}</span>
        <span class="rank-score">S=${format2(r.skorAkhir)} · M1=${format2(r.m1)} · M2=${format2(r.m2)} · ${categoryForScore(r.skorAkhir)}</span>
      </li>`).join('');
  }

  function renderSearchResults() {
    const panel = document.getElementById('search-panel');
    if (state.searchMode === 'all') {
      panel.hidden = true;
      return;
    }
    const matches = searchRecords(state.scoredRecords, state.searchMode, state.searchKey);
    panel.hidden = false;
    if (matches.length === 0) {
      panel.innerHTML = `<p>Tidak ditemukan record dengan ${state.searchMode === 'id' ? 'ID' : 'nama memuat'} “${escapeHtml(state.searchKey)}”.</p>`;
      return;
    }
    panel.innerHTML = `<p>Ditemukan ${matches.length} record:</p>` + matches.map((r) => `
      <div class="search-hit">
        <strong>ID ${escapeHtml(r.id)} — ${escapeHtml(r.nama)}</strong>
        ${statusBadge(r.status)}<br>
        Daya ${format2(r.dayaWatt)} W · Durasi ${format2(r.durasiJamPerHari)} jam/hari ·
        Frekuensi ${format2(r.frekuensiKaliPerHari)} kali/hari<br>
        ${r.status === 'VALID'
    ? `M1=${format2(r.m1)} · M2=${format2(r.m2)} · S=${format2(r.skorAkhir)}`
    : `Alasan: ${escapeHtml(r.alasan)}`}
      </div>`).join('');
  }

  function renderAll() {
    renderSummary();
    renderTable();
    renderRanking();
    renderSearchResults();
  }

  function readFormValue(id) {
    return document.getElementById(id).value.trim();
  }

  function handleAdd(event) {
    event.preventDefault();
    const record = {
      id: readFormValue('add-id'),
      nama: readFormValue('add-nama'),
      dayaWatt: toNumber(readFormValue('add-daya')),
      durasiJamPerHari: toNumber(readFormValue('add-durasi')),
      frekuensiKaliPerHari: toNumber(readFormValue('add-frekuensi')),
      targetPenghematanPersen: toNumber(readFormValue('add-target')),
      realisasiPenghematanPersen: toNumber(readFormValue('add-realisasi')),
      hariPerPeriode: toInt(readFormValue('add-hari'), -1),
      tarifRpPerKwh: toNumber(readFormValue('add-tarif')),
      statusCsv: '',
      dataOrigin: 'SYNTHETIC',
      seed: toInt(readFormValue('add-seed'), -1),
    };
    if (record.id !== '' && state.workingRecords.some((r) => r.id === record.id)) {
      document.getElementById('add-message').textContent = `ID ${record.id} sudah ada; gunakan ID unik.`;
      return;
    }
    state.workingRecords.push(record);
    state.lastResult = computeScores(state.workingRecords);
    state.scoredRecords = state.lastResult.records;
    state.ranking = rankRecords(state.scoredRecords);
    document.getElementById('add-message').textContent =
      `Record ${record.id || '(tanpa ID)'} ditambahkan dengan status ${state.scoredRecords[state.scoredRecords.length - 1].status}.`;
    document.getElementById('add-form').reset();
    renderAll();
  }

  function handleSearch(event) {
    event.preventDefault();
    const mode = document.getElementById('search-mode').value;
    const key = readFormValue('search-key');
    if (key === '') {
      state.searchMode = 'all';
      state.searchKey = '';
    } else {
      state.searchMode = mode;
      state.searchKey = key;
    }
    renderSearchResults();
  }

  function handleReset() {
    resetData();
    renderAll();
    document.getElementById('add-message').textContent = '';
  }

  function init() {
    resetData();
    renderAll();
    document.getElementById('add-form').addEventListener('submit', handleAdd);
    document.getElementById('search-form').addEventListener('submit', handleSearch);
    document.getElementById('reset-button').addEventListener('click', handleReset);
  }

  document.addEventListener('DOMContentLoaded', init);
}

if (typeof module !== 'undefined' && module.exports) {
  module.exports = {
    DATASET_CSV,
    WEIGHTS,
    parseCsv,
    validateRecord,
    computeScores,
    rankRecords,
    format2,
    format6,
    categoryForScore,
    searchRecords,
  };
}
