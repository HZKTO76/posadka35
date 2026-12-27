// Запись стерео из Tests/Traffic.cpp. Номер старта 0…4, 5 — перекрёсток Энергетиков.
// node tools/test/unreal-passby.mjs ./PassBy trace.json [--wav file.wav [run wet start seconds x y yaw]]
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';

const fx=fileURLToPath(new URL('../../unreal/Content/PosadkaData/runtime/fx/',import.meta.url));
const [bin,trace,mode,wav,run='5',wet='0',start='0',seconds,x,y,yaw]=process.argv.slice(2);
assert(bin && trace && (!mode || (mode==='--wav' && wav)), 'Нужны PassBy и trace.json [--wav file.wav]');
const {runs}=JSON.parse(fs.readFileSync(trace,'utf8'));
assert.equal(runs.length,6);

function render(index,water,file) {
  const {frames,player}=runs[index];
  const first=Math.round(Number(start)*20);
  const end=seconds===undefined?frames.length:first+Math.round(Number(seconds)*20);
  assert(first>=0 && first<end && end<=frames.length);
  assert(water>=0 && water<=1);
  const eye=[x??player[0],y??player[1],yaw??player[2]].map(Number);
  assert(eye.every(Number.isFinite));
  const rows=[[end-first,water,...eye].join(' ')];
  for(let i=first;i<end;i++){
    const {cars,t}=frames[i];
    assert(Math.abs(t-i/20)<1e-6 && cars.length===9);
    for (const c of cars) {
      if (!c) { rows.push('0'); continue; }
      assert(c.length===8 && c.every(Number.isFinite) && c[6]>0 && c[6]<=5);
      rows.push([c[6],c[0],c[1],c[2],c[3],c[7]].join(' '));
    }
  }
  const proc=spawnSync(bin,[fx,...(file?['--wav',file]:['--trace'])],{
    input:rows.join('\n')+'\n',encoding:'utf8',stdio:['pipe','inherit','inherit']});
  if(proc.error) throw proc.error;
  assert.equal(proc.status,0);
  if(file) assert.equal(fs.statSync(file).size,44+(end-first)*2400*4);
}
if(wav) render(Number(run),Number(wet),wav);
else for(const index of runs.keys()) render(index,index%2);
