// node tools/test/unreal-finishes.mjs [каталог PosadkaData]
// Проверяем UV0 в самом P35M, в том числе после разбиения длинных рёбер.
import assert from 'node:assert/strict';
import { mkdtempSync, readFileSync, readdirSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import * as T from 'three';
import { vertMat } from '../../js/util.js';
import { Writer } from '../unreal/mesh.mjs';

function* sections(dir, file, materials) {
  const data = readFileSync(join(dir, 'meshes', file));
  assert.equal(data.toString('ascii', 0, 4), 'P35M', file);
  assert.equal(data.readUInt32LE(4), 1, file);
  let start = 12;
  for (let s = 0; s < data.readUInt32LE(8); ++s) {
    const row = materials[data.readUInt32LE(start)];
    const nv = data.readUInt32LE(start + 4), ni = data.readUInt32LE(start + 8);
    start += 12;
    assert(row && nv >= 3 && ni >= 3 && ni % 3 === 0 && start + 36*nv + 4*ni <= data.length, file);
    yield {row, data, start, nv, ni};
    start += 36*nv + 4*ni;
  }
  assert.equal(start, data.length, file);
}

// Маленькие сетки выявляют перестановку R/M, двойной переворот V, потерю
// текстур и ложную подмену иных атрибутов rm (например, у разметки).
function writerTest(dir) {
  const writer = new Writer(dir, {mats: {}});
  function tri(material, useUV = true, useRM = true) {
    const g = new T.BufferGeometry();
    const attr = (name, size, values) => g.setAttribute(name, new T.Float32BufferAttribute(values, size));
    attr('position', 3, [0,0,0, 1,0,0, 0,1,0]);
    attr('color', 3, Array(9).fill(1));
    if (useUV) attr('uv', 2, [.25,.125, .5,.75, 1,0]);
    if (useRM) attr('rm', 2, [.25,.75, -1,2, 1,0]);
    return new T.Mesh(g, material);
  }
  const write = (name, ...meshes) => {
    writer.mesh(name, meshes);
    const groups = [...sections(dir, name+'.p35', writer.materials)];
    assert.equal(groups.length, 1);
    const {row,data,start,nv} = groups[0];
    const uv = Array.from({length:nv}, (_,i) =>
      [data.readFloatLE(start+36*i+24), data.readFloatLE(start+36*i+28)]);
    return {row, uv};
  };
  const raw = [[.25,.875], [.5,.25], [1,1]];
  const rm = [[-12.25,-12.75], [-12,-13], [-13,-12]];
  const simple = new T.MeshStandardMaterial({vertexColors:true, roughness:1});
  // Одна секция с одинаковым MI, но разными данными в отдельных примитивах.
  const combo = write('combo', tri(vertMat()), tri(simple), tri(vertMat(), false), tri(vertMat(), true, false));
  assert.deepEqual(combo.uv, [...rm,...raw,...rm,...raw]);
  assert.deepEqual(write('empty', tri(vertMat(), false, false)).uv, [[0,1],[0,1],[0,1]]);
  for (const [slot,key] of [['map','base'], ['normalMap','normal']]) {
    const tex = new T.DataTexture(new Uint8Array([128,128,255,255]),1,1);
    tex.flipY = true;
    const result = write(key,tri(vertMat({[slot]:tex})));
    assert(result.row[key]);
    assert.deepEqual(result.uv, raw);
  }
  assert.deepEqual(write('cutout', tri(vertMat({alphaTest:.5}))).uv, raw);
  assert.deepEqual(write('glass', tri(vertMat({transparent:true,opacity:.5}))).uv, raw);
}

const tmp = mkdtempSync(join(tmpdir(),'p35-finish-'));
try { writerTest(tmp); } finally { rmSync(tmp,{recursive:true,force:true}); }

const root = process.argv[2] || 'unreal/Content/PosadkaData';
const materials = JSON.parse(readFileSync(join(root,'materials.json')));
const kinds = new Set();
let tagged=0, plain=0, motor=0, rubber=0, polished=0;
for (const file of readdirSync(join(root,'meshes'))) {
  if (!file.endsWith('.p35')) continue;
  for (const {row,data,start,nv,ni} of sections(root,file,materials)) {
    const surface = row.type==='Surface' && !row.base && !row.normal;
    const module = /^mod_(air|boost)_[0-3]\.p35$/.test(file);
    if (module) assert(surface,file+' — материал двигателя с посторонней картой');
    const tags = new Uint8Array(nv);
    for (let i=0, p=start; i<nv; ++i,p+=36) {
      const r=-12-data.readFloatLE(p+24), m=-12-data.readFloatLE(p+28);
      if (!Number.isFinite(r+m)) assert.fail(file+' — неверная UV0');
      const marker = r>=-.001 && m>=-.001 && r<=1.001 && m<=1.001;
      if (marker) {
        if (!surface || r<0 || r>1 || m<0 || m>1) assert.fail(file+' — неверный маркер покрытия');
        tags[i]=1;
        ++tagged;
      } else if (surface) ++plain;
      if (module || (file==='mod_hood_6.p35' && surface))
        assert(marker,file+' — отсутствует пара шероховатости и металличности');
      if (row.type==='Surface' && !data[p+35]) {
        assert.match(file,/^mod_(hood_6|boost_[0-3])\.p35$/);
        assert(marker,'У сборки двигателя потеряно покрытие');
        ++motor;
        kinds.add(Math.round(100*r)*101+Math.round(100*m));
        if (r>.55 && m<.05) ++rubber;
        if (r<.45 && m>.7) ++polished;
      }
    }
    // Декодер UE работает на пикселях, поэтому смешивание двух режимов
    // UV между вершинами даже одной грани дало бы полосу на материале.
    if (!surface) continue;
    const end = start+nv*36+ni*4;
    for (let p=start+nv*36; p<end; p+=12) {
      const a=data.readUInt32LE(p), b=data.readUInt32LE(p+4), c=data.readUInt32LE(p+8);
      if (Math.max(a,b,c)>=nv || tags[a]!==tags[b] || tags[a]!==tags[c])
        assert.fail(file+' — смешанные UV и параметры покрытия на грани '+p);
    }
  }
}
assert(tagged>motor && plain>0,'Должны сохраниться и обычные поверхности, и vertMat');
assert(motor>10000 && kinds.size>=24 && rubber>0 && polished>0,'Пропали различия резины и металла мотора');
console.log('P35M покрытия', {tagged, plain, motor, pairs:kinds.size, rubber, polished});
