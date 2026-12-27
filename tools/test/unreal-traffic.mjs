// Водители в пяти стартовых точках и у светофора на Энергетиков.
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';

const data=fileURLToPath(new URL('../../unreal/Content/PosadkaData/runtime/',import.meta.url));
const [bin,trace]=process.argv.slice(2);
assert(bin,'Укажите исполняемый файл Tests/Traffic.cpp и необязательный путь записи кадров');
const {starts}=JSON.parse(fs.readFileSync(data+'world.json','utf8'));
const rows=starts.map(({position:[x,y],yaw})=>[x*.01,y*.01,yaw*Math.PI/180]);
assert.equal(rows.length,5);
const proc=spawnSync(bin,[data+'traffic.bin',...(trace?[trace]:[])],{
  input:rows.map(p=>p.join(' ')).join('\n'),encoding:'utf8',stdio:['pipe','inherit','inherit']});
if (proc.error) throw proc.error;
assert.equal(proc.status,0);
if (trace) {
  const {runs,posts}=JSON.parse(fs.readFileSync(trace,'utf8'));
  assert.equal(posts.length,4);
  assert.equal(runs.length,6);
  for(const [index,{frames}] of runs.entries()){
    assert.equal(frames.length,index===5 ? 960 : 160);
    for(const [i,f] of frames.entries()){
      assert.equal(f.cars.length,9);
      assert(Math.abs(f.t-i/20)<1e-6 && !f.lights.every(l=>l===4));
    }
  }
}
