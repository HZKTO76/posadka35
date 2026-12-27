// node tools/test/unreal-paint.mjs [путь к PosadkaData]
import { strict as assert } from 'node:assert';
import fs from 'node:fs';
import path from 'node:path';

const root = process.argv[2] || 'unreal/Content/PosadkaData';
const json = file => JSON.parse(fs.readFileSync(path.join(root, file+'.json')));
const materials = json('materials'), world = json('runtime/world');
const cars = new Set(), wheels = new Set(), parts = new Set();
for (const car of world.vehicles) {
  cars.add(car.body);
  for (const tuned of car.tuning || []) cars.add(tuned.body);
  for (const wheel of car.wheels) wheels.add(wheel.model);
  if (!car.custom) continue;
  cars.add(car.custom.base);
  for (const slot of car.custom.slots) for (const option of slot.options) {
    for (const key of [...(option.wheels||[]), ...(option.hubs||[])]) wheels.add(key);
    if (option.mesh) parts.add(option.mesh);
    for (const fit of option.fits || []) parts.add(fit.mesh);
  }
}

const unit = v => Number.isFinite(v) && v >= 0 && v <= 1;
for (const [id, row] of materials.entries()) {
  assert.equal('paintColor' in row, row.type==='Paint', 'MI_'+id);
  if (row.type !== 'Paint') continue;
  assert(row.paintColor.length===3 && row.paintColor.every(unit));
  assert([row.clearCoat,row.clearCoatRoughness,row.flakeStrength].every(unit));
  assert.equal(row.opacity,1);
}

const painted=new Map();
let enabled=0, fixed=0;
for (const key of Object.keys(json('stats'))) {
  const bytes=fs.readFileSync(path.join(root,'meshes',key+'.p35'));
  let at=12;
  for (let section=0; section<bytes.readUInt32LE(8); ++section) {
    const id=bytes.readUInt32LE(at), n=bytes.readUInt32LE(at+4), indices=bytes.readUInt32LE(at+8);
    at+=12;
    if (materials[id].type==='Paint') {
      assert(cars.has(key) || parts.has(key), key+' — лишний участок эмали');
      assert(!wheels.has(key), key+' — окрашены колёса');
      let active=0;
      for (let off=at+35;off<at+n*36;off+=36) {
        const alpha=bytes[off];
        assert(alpha===0 || alpha===255, key+' — неверная маска');
        if (alpha) active++;
      }
      enabled+=active; fixed+=n-active;
      if (active) painted.set(key,id);
    }
    at+=n*36+indices*4;
  }
}
for (const key of cars) assert(painted.has(key), key+' — нет окрашиваемого кузова');
const base=painted.get(world.vehicles[0].body);
for (const key of ['mod_fbumper_0','mod_hood_0','mod_rbumper_0','mod_ffender_2','mod_skirt_2']) {
  assert.equal(painted.get(key),base, key+' — не совпадает заводской цвет');
}
for (const key of ['mod_hood_1','mod_headlight_0','mod_taillight_0',world.garage]) {
  assert(!painted.has(key), key+' — окрашены карбон, оптика или бокс');
}
assert(enabled>0 && fixed>0);
console.log('Материалы кузова', {models:painted.size, enabled, fixed});
