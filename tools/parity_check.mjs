import { createRequire } from 'module';

const require = createRequire(import.meta.url);
const app = require('../web/app.js');

const parsed = app.parseCsv(app.DATASET_CSV);
if (parsed.length !== 30) {
  console.log(`LOAD_FAIL rows=${parsed.length}`);
  process.exit(1);
}

const result = app.computeScores(parsed);
if (result.validCount !== 30) {
  console.log(`VALIDATE_FAIL valid=${result.validCount}`);
  process.exit(1);
}

const byId = new Map(result.records.map((record) => [record.id, record]));
for (const id of ['1', '17', '23', '29', '30']) {
  const record = byId.get(id);
  if (!record) {
    console.log(`MISSING ${id}`);
    process.exit(1);
  }
  console.log(`VEC ${record.id} ${app.format6(record.m1)} ${app.format6(record.m2)} ${app.format6(record.skorAkhir)}`);
}

function makeRecord(id, durasi, daya) {
  return {
    id,
    nama: 'Uji Zona-99',
    dayaWatt: daya,
    durasiJamPerHari: durasi,
    frekuensiKaliPerHari: 2.0,
    targetPenghematanPersen: 20.0,
    realisasiPenghematanPersen: 10.0,
    hariPerPeriode: 30,
    tarifRpPerKwh: 1500.0,
    dataOrigin: 'SYNTHETIC',
    seed: 42,
  };
}

const incomplete = makeRecord('901', NaN, 100.0);
console.log(`STATUS INCOMPLETE ${app.validateRecord(incomplete).status}`);

const invalid = makeRecord('902', 2.0, 0.0);
console.log(`STATUS INVALID ${app.validateRecord(invalid).status}`);
