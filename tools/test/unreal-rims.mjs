// node tools/test/unreal-rims.mjs [путь к PosadkaData] после экспорта
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { DEF, hsv } from '../../js/tune3d.js';

const root = process.argv[2] || 'unreal/Content/PosadkaData';
const json = key => JSON.parse(fs.readFileSync(path.join(root,key+'.json')));
const materials = json('materials');
const car = json('runtime/world').vehicles.find(v=>v.type==='sarai');
const slot = car.custom.slots.find(s=>s.id==='rims');
const keys = new Set(car.wheels.map(w=>w.model));
for (const option of slot.options) {
  assert.equal(option.bySize.length, car.custom.sizes.length,option.name);
  assert.deepEqual(option.bySize[0],option.wheels,option.name);
  for (const wheels of option.bySize) {
    assert.equal(wheels.length,4);
    wheels.forEach(model=>keys.add(model));
  }
}
const defaults = {RimFace:DEF.rims.f.c1, RimLip:DEF.rims.f.c2};
const unit = x => Number.isFinite(x) && x>=0 && x<=1;
for (const [id,m] of materials.entries()) {
  const color = defaults[m.type];
  assert.equal('rimColor' in m,!!color,'MI_'+id);
  if (!color) continue;
  assert.deepEqual(m.rimColor,hsv(color).toArray(),'MI_'+id+' — заводской цвет');
  assert.equal(m.metallic,color[3]);
  assert.equal(m.clearCoat,color[5]);
  assert([m.roughness,m.clearCoatRoughness].every(unit));
  assert.equal(m.opacity,1);
  assert.equal(m.emission,0);
  assert(!('paintColor' in m || 'flakeStrength' in m));
}

let faces=0, lips=0, hardware=0;
const seen=new Set();
for (const name of Object.keys(json('stats'))) {
  const bytes=fs.readFileSync(path.join(root,'meshes',name+'.p35'));
  const wheel=keys.has(name), present=new Set();
  let offset=12, fixed=0, shaded=false, hardwareColor=false;
  for (let i=0; i<bytes.readUInt32LE(8); i++) {
    const {type}=materials[bytes.readUInt32LE(offset)];
    const vertices=bytes.readUInt32LE(offset+4), indices=bytes.readUInt32LE(offset+8);
    offset+=12;
    const end=offset+vertices*36;
    if (defaults[type]) {
      assert(wheel,name+' — материал диска за пределами колеса');
      assert(!present.has(type),name+' — повторный канал '+type);
      present.add(type);
      // Полный диапазон яркости должен пережить перекраску. Повторное
      // умножение на заводской цвет при экспорте затемнило бы весь диск.
      let min=255,max=0;
      for (let p=offset+32; p<end; p+=36) {
        const c=bytes[p];
        assert(c===bytes[p+1] && c===bytes[p+2] && bytes[p+3]===255,name);
        min=Math.min(min,c); max=Math.max(max,c);
      }
      assert.equal(max,255,name+' — запечён исходный цвет '+type);
      // У цельного листа с восемью окнами лицевая сторона белая.
      // Там затенение есть только на ободе.
      if (min<max) shaded=true;
      if (type==='RimFace') faces+=vertices;
      else lips+=vertices;
    } else if (wheel) {
      assert.equal(type,'Surface',name+' — неверное покрытие фурнитуры');
      fixed+=vertices;
      for (let p=offset+32; p<end; p+=36)
        if (bytes[p]!==bytes[p+1] || bytes[p]!==bytes[p+2]) hardwareColor=true;
    }
    offset=end+indices*4;
  }
  if (!wheel) continue;
  assert.deepEqual(present,new Set(Object.keys(defaults)),name+' — нет обоих каналов');
  assert(shaded,name+' — потеряно затенение');
  assert(hardwareColor,name+' — пропала неокрашиваемая фурнитура');
  hardware+=fixed;
  seen.add(name);
}
assert.deepEqual(seen,keys);
console.log('Диски «Сарая»', {models:keys.size, faces, lips, fixed:hardware});
