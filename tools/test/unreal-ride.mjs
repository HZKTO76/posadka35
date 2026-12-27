// node tools/test/unreal-ride.mjs ./ride [путь к PosadkaData]
// Проверка живой последовательности -StanceTour на демонстрационной сборке.
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';
import path from 'node:path';

const [program,dir='unreal/Content/PosadkaData']=process.argv.slice(2);
assert(program,'Передайте путь к собранному Tests/Ride.cpp');
const args=[fileURLToPath(new URL('unreal-style.mjs',import.meta.url)),program,dir,'--layers',
  path.join(dir,'..','PosadkaExamples','Sever35.p35save'),path.join(dir,'runtime','stance.bin')];
execFileSync(process.execPath,args,{stdio:'inherit'});
const log=execFileSync(process.execPath,[...args,'--tour'],{encoding:'utf8'});
const frames=log.trim().split(/\r?\n/).map(line=>line.split(/\s+/).map(Number));
assert.equal(frames.length,419);
const direction=f=>Math.atan2(f[2]-f[5],f[1]-f[4]);
const gap=(a,b)=>Math.hypot(...a.map((v,i)=>v-b[i]));
let maxTurn=0, moving=0;
for (const [i,f] of frames.entries()) {
  assert.equal(f.length,26);
  assert(f.every(Number.isFinite));
  const last=frames[i?i-1:0];
  assert(Math.abs(f[0]-1-i/24)<1e-6);
  assert(f[7]>45 && f[7]<70 && f[8]>=0 && f[8]<11);
  assert(f[2]>150 && f[3]>40,'Камера внутри автомобиля');
  const angle=Math.abs(direction(f)-direction(last))*180/Math.PI;
  maxTurn=Math.max(angle,maxTurn);
  assert(angle<10 && gap(f.slice(4,7),last.slice(4,7))<24,'Скачок камеры в кадре '+i);
  assert(Math.abs(f[8]-last[8])<1.6,'Рывок пневмы в кадре '+i);
  assert(f[13]<=f[17]+1e-6 && f[21]===0 && f[25]===0);
  for (const j of [10,18]) {
    assert(f[j]===-f[j+4] && f[j+2]===-f[j+6]);
    assert(f[j+1]>=0 && Math.abs(f[j+1]-f[j+5])<.001);
  }
  if (angle>.001) ++moving;
}
assert(moving>55);
assert(frames[170][13]<-.7 && frames[205][17]>.7);
for (const i of [170,205]) assert(Math.round(170-10*frames[i][8])===79);
assert(frames[0][8]===0 && frames[351][8]<.01);
const end=frames.at(-1);
assert(Math.abs(end[8]-10.9)<.01 && end[12]===-.12 && end[20]===-.15);
assert(gap(end.slice(1,7),frames[0].slice(1,7))<.01);
console.log('Север 35 — проверены',frames.length,'кадров, поворот камеры за кадр до',maxTurn.toFixed(2),'градуса');
