// node tools/unreal/soft.mjs <каталог PosadkaData> — исходные кузовные решётки для UE.
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { Group } from 'three';
import { TYPES } from '../../js/car.js';
import { Soft, NX, NY, NZ } from '../../js/soft.js';

// Конструктор Soft вычисляет решётку до build(). Рендер, подвеска и копии
// мешей при экспорте не нужны. Четыре массы колёс не входят в узлы кузова.
class BodyGrid extends Soft {
  build() {}
}

function bodyData(type) {
  const s = new BodyGrid({T:TYPES[type],wh:[]},new Group());
  const nodes = NX*NY*NZ;
  const data = Buffer.alloc(16+nodes*16+s.nb*32);
  data.write('P35S',0,'ascii');
  data.writeUInt32LE(1,4);
  data.writeUInt32LE(nodes,8);
  data.writeUInt32LE(s.nb,12);
  let offset=16;
  const f32 = v => {
    if (!Number.isFinite(Math.fround(v))) throw Error('Некорректное число в решётке '+type+' по смещению '+offset);
    offset=data.writeFloatLE(v,offset);
  };
  // Точки в локальных осях Three.js, метры и килограммы. X меняется первым.
  for (let i=0;i<nodes;i++) {
    f32(s.r0[i*3]); f32(s.r0[i*3+1]); f32(s.r0[i*3+2]); f32(s.m[i]);
  }
  // A, B — uint16. Далее 7 float32, в том числе ось упора AX (0, X=1, Y=2, Z=3).
  for (let i=0;i<s.nb;i++) {
    offset=data.writeUInt16LE(s.A[i],offset);
    offset=data.writeUInt16LE(s.B[i],offset);
    f32(s.K[i]); f32(s.L0[i]); f32(s.Y[i]); f32(s.KN[i]);
    f32(s.CD[i]); f32(s.AX[i]); f32(s.KB[i]);
  }
  return data;
}

export function writeSoft(dir) {
  if (NX!==7 || NY!==5 || NZ!==20) throw Error('Для P35S требуется решётка ПК 7×5×20');
  mkdirSync(join(dir,'runtime'),{recursive:true});
  for (const type of Object.keys(TYPES)) {
    const body=type==='sarai'?'saray':type;
    writeFileSync(join(dir,'runtime',body+'.soft'),bodyData(type));
  }
}

if (process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)) {
  if (!process.argv[2]) throw Error('Укажи каталог выгрузки');
  writeSoft(resolve(process.argv[2]));
}
