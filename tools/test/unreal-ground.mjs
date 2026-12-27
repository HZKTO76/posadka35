// node tools/test/unreal-ground.mjs ./TrafficGround [--heights trace.json ground.json]
// В копию записи Traffic.cpp добавляется frame.ground в порядке frame.cars.
// Пустому слоту соответствует null, машине — [Z в метрах, Pitch, Roll] в радианах UE.
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {existsSync, readFileSync, statSync, writeFileSync} from 'node:fs';
import {resolve} from 'node:path';
import {fileURLToPath} from 'node:url';

const [bin,mode,input,output]=process.argv.slice(2);
assert(bin && (process.argv.length===3 || (mode==='--heights' && process.argv.length===6)),
  'Укажите путь к программе Tests/TrafficGround.cpp и при необходимости --heights trace.json ground.json');
const root=fileURLToPath(new URL('../../unreal/Content/PosadkaData/',import.meta.url));
const {vehicles,tiles}=JSON.parse(readFileSync(root+'runtime/world.json','utf8'));
const rows=[],cars=vehicles.slice(1,6);
assert.equal(cars.length,5);
for (const {body,wheels,radius} of cars) {
  assert.match(body,/^[a-z0-9_]+$/);
  assert.equal(wheels.length,4);
  const hubs=wheels.flatMap(({position,front,left},i)=>{
    assert(position.length===3 && position.every(Number.isFinite));
    const [x,y,z]=position;
    assert(front===(i<2) && front===(x>0) && left===(i%2===0) && left===(y<0));
    assert(Math.abs(z-radius+.4)<.1,'Обжатие шины '+body);
    return position.map(n=>n*.01);
  });
  rows.push([body,...hubs]);
}
const city=tiles.filter(t=>t.mesh);
assert(city.length>0);
rows.push([city.length]);
for (const {mesh,center} of city) {
  assert.match(mesh,/^city_[0-9]+$/);
  assert(center.length===3 && center.every(Number.isFinite));
  rows.push([mesh,...center]);
}

const poses=[];
let trace;
if (mode) {
  assert.notEqual(resolve(input),resolve(output),'Записывайте результат в другой файл');
  if (existsSync(output)) {
    const a=statSync(input),b=statSync(output);
    assert(a.ino!==b.ino || a.dev!==b.dev, 'Вход и выход указывают на один файл');
  }
  trace=JSON.parse(readFileSync(input,'utf8'));
  for (const run of trace.runs) {
    let previous;
    for (const frame of run.frames) {
      frame.ground=frame.cars.map((car,index)=>{
        if (car===null) return null;
        const [x,y,yaw,,,,type]=car,old=previous?.cars[index];
        assert([x,y,yaw,frame.t].every(Number.isFinite));
        assert(Number.isInteger(type) && type>=1 && type<=cars.length);
        const dt=old && Math.hypot(x-old[0],y-old[1])<5 ? frame.t-previous.t : 0;
        rows.push([index,dt,type,x,y,yaw]);
        const result=[];
        poses.push(result);
        return result;
      });
      previous=frame;
    }
  }
}
const child=spawnSync(bin,mode ? [root,mode] : [root],{
  input:rows.map(row=>row.join(' ')).join('\n')+'\n',
  stdio:['pipe','pipe','inherit'],encoding:'utf8',maxBuffer:16*1024*1024
});
if (child.error) throw child.error;
assert.equal(child.status,0);
if (mode) {
  const result=child.stdout.trim().split('\n');
  assert.equal(result.length,poses.length);
  for (const [i,line] of result.entries()) {
    const values=line.trim().split(/\s+/).map(Number);
    assert(values.length===3 && values.every(Number.isFinite));
    poses[i].push(...values);
  }
  writeFileSync(output,JSON.stringify(trace)+'\n');
}
