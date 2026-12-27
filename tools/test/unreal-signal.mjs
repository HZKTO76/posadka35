// node tools/test/unreal-signal.mjs ./signal [каталог PosadkaData]
// В go.sh запускается настоящий Light из js/yard.js и его модель для ПК.
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {readFileSync} from 'node:fs';
import {resolve} from 'node:path';
import {fileURLToPath} from 'node:url';

function verifyMeshes(light, dir) {
  const materials=JSON.parse(readFileSync(resolve(dir,'materials.json')));
  const {L}=light.h[0];
  const head=L[0].parent.children.find(o=>o.isMesh && !L.includes(o));
  // На каждой проверке зажигаем соответствующую линзу первой улицы.
  for (const [name,obj,t] of [['head',head,0],['red',L[0],18],['yellow',L[1],14],['green',L[2],0]]) {
    light.t=t;
    light.update(0);
    const bytes=readFileSync(resolve(dir,'meshes','signal_'+name+'.p35'));
    assert.equal(bytes.toString('ascii',0,4), 'P35M');
    assert.equal(bytes.readUInt32LE(8), 1, 'У каждой линзы свой общий слот');
    const row=materials[bytes.readUInt32LE(12)];
    assert.equal(row.type,'Surface');
    assert.equal(row.emission,0);
    const expected=obj.material.color.toArray().map(c=>Math.round(c*255/12));
    const lo=[Infinity,Infinity,Infinity], hi=lo.map(x=>-x);
    for (let n=bytes.readUInt32LE(16),off=24;n>0;--n,off+=36) {
      for (let i=0;i<3;++i) {
        const value=bytes.readFloatLE(off+i*4);
        lo[i]=Math.min(lo[i],value);
        hi[i]=Math.max(hi[i],value);
        if (obj!==head) assert.equal(bytes[off+32+i],expected[i],name);
      }
    }
    obj.geometry.computeBoundingBox();
    const {min,max}=obj.geometry.boundingBox;
    const bounds=[min.z,-max.x,min.y,max.z,-min.x,max.y];
    [...lo,...hi].forEach((v,i)=>assert(Math.abs(v-100*bounds[i])<.001, 'Границы '+name));
  }
}

if (!process.env.SIGNAL_TEST) {
  assert(process.argv[2], 'Нужен путь к скомпилированному unreal/Tests/Signal.cpp');
  const go = fileURLToPath(new URL('./go.sh', import.meta.url));
  execFileSync('bash', [go, `await import(${JSON.stringify(import.meta.url)})`], {
    env: {...process.env, SEED:'7', PC_HIGH:'1', SIGNAL_TEST:resolve(process.argv[2]),
      SIGNAL_DATA:process.argv[3] ? resolve(process.argv[3]) : ''},
    stdio:'inherit',
  });
} else {
  const light = globalThis.W?.tl;
  assert(light, 'На перекрёстке отсутствует светофор');
  const times = Array.from({length:4*36*60}, (_,i)=>i/60);
  // В частности, проверяем строгую границу красного с жёлтым при +18 с.
  for (const start of [0,36,72,108,36000]) {
    for (const shift of [0,14,16.6,17,18,32,34.6,35,36]) {
      const t=start+shift, d=t*Number.EPSILON;
      times.push(t-d,t,t+d);
    }
  }
  const result = execFileSync(process.env.SIGNAL_TEST, ['--samples'], {
    input:times.join('\n')+'\n', encoding:'utf8',
  }).trim().split('\n').map(row=>row.split(' ').map(Number));
  assert.equal(result.length, times.length+4);
  assert.equal(light.h.length, 4);
  const approaches = light.h.map(({L,a},i)=>{
    const post=L[0].parent, {x,y,z}=post.position, yaw=post.rotation.y;
    const expected=[z*100,-x*100,y*100,-yaw*180/Math.PI,a+1,L[0].position.z*100,
      ...L.map(lens=>lens.position.y*100)];
    assert.equal(result[i].length, expected.length);
    for (let j=0;j<expected.length;j++)
      assert(Math.abs(result[i][j]-expected[j])<.001, 'Неверная поза стойки или линзы '+i);
    return {L,a,fx:-Math.sin(yaw),fz:-Math.cos(yaw)};
  });
  const saved=light.t;
  if (process.env.SIGNAL_DATA) verifyMeshes(light,process.env.SIGNAL_DATA);
  for (const [index,time] of times.entries()) {
    light.t=time;
    light.update(0);
    const native=result[index+4];
    for (const {L,a,fx,fz} of approaches) {
      let mask=0;
      L.forEach(({material:{color}},i)=>{
        if (Math.max(color.r,color.g,color.b)>1) mask|=1<<i;
      });
      assert.equal(native[2*a], mask, `Линзы, ось ${a+1}, ${time} с`);
      assert.equal(native[2*a+1], +light.stop(fx,fz), `Остановка, ось ${a+1}, ${time} с`);
    }
  }
  light.t=saved;
  light.update(0);
  console.log('Сигналы UE и браузера совпали, 4 стойки, 12 линз, отсчётов',times.length);
}
