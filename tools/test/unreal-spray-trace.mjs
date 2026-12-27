// node tools/test/unreal-spray-trace.mjs ./SprayTrace ground.json spray.bin
// 960 кадров по 50 мс. В каждом u16 LE количества и за ним записи по 12 байт.
// Позиция i16[3] от (6690,-97560,-400) см, скорость i8[3] по 20 см/с,
// радиус u8 в мм, непрозрачность u8, маска u8 (1 взвесь, 2 капля).
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {readFileSync} from 'node:fs';
import {resolve} from 'node:path';

const [program,input,output]=process.argv.slice(2);
assert(program && input && output?.endsWith('.bin') && resolve(input)!==resolve(output));
const path=new URL('../../unreal/Content/PosadkaData/runtime/world.json',import.meta.url);
const models=JSON.parse(readFileSync(path,'utf8')).vehicles.slice(1,6);
const {frames}=JSON.parse(readFileSync(input,'utf8')).runs[5];
assert.equal(models.length,5);
assert.equal(frames.length,960);
const rows=[];
for (const {wheels} of models) {
  assert.equal(wheels.length,4);
  for (const {position} of wheels) {
    assert(position.length===3 && position.every(Number.isFinite));
    rows.push(position.join(' '));
  }
}
for (const [i,{t,cars,ground}] of frames.entries()) {
  assert(Math.abs(i*.05-t)<1.e-6);
  assert(cars.length===9 && ground?.length===9);
  rows.push('.05');
  for (const [j,car] of cars.entries()) {
    if (car===null) { rows.push('0'); continue; }
    const [x,y,yaw,speed,steer,,id]=car,[z,pitch,roll]=ground[j];
    assert(Number.isInteger(id) && id>=1 && id<=5);
    const values=[id,x*100,y*100,z*100,yaw,pitch,roll,steer,speed];
    assert(values.every(Number.isFinite));
    rows.push(values.join(' '));
  }
}
execFileSync(program,[output],{input:rows.join('\n')+'\n',stdio:['pipe','inherit','inherit']});
const b=readFileSync(output);
let p=0,peak=0,mist=0,drops=0,active=0;
for (let i=0;i<frames.length;i++) {
  const n=b.readUInt16LE(p); p+=2;
  assert(n<=960*9);
  if (n) active++;
  peak=Math.max(peak,n);
  for (let j=0;j<n;j++,p+=12) {
    const dist=Math.hypot(b.readInt16LE(p),b.readInt16LE(p+2),b.readInt16LE(p+4));
    assert(dist<=4201);
    assert(b[p+9]>=2 && b[p+9]<=140 && b[p+10]<=197);
    if (b[p+11]===1) { assert(b[p+9]>=28); mist++; }
    else { assert.equal(b[p+11],2); assert(b[p+9]<=7); drops++; }
  }
}
assert.equal(p,b.length);
assert(mist>0 && drops>0 && active>0);
console.log('SprayTrace',{frames:frames.length,active,peak,mist,drops,bytes:p});
