// Проверяем назначение материалов по секциям P35M и прогоняем C++ по улицам реального экспорта.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import path from 'node:path';
const root=process.argv[3]||'unreal/Content/PosadkaData';
const read=file=>fs.readFileSync(path.join(root,file));
const world=JSON.parse(read('runtime/world.json')), mats=JSON.parse(read('materials.json'));
const {slots,optics}=world.vehicles[0].custom;
assert.equal(mats.filter(m=>m.streetLens).length,1);
assert.equal(mats[world.streetLens].streetLens,true);
assert.deepEqual(mats.map(m=>m.roadSurface).filter(Boolean).sort(),['dirt','mark','road']);
const road=mats.find(m=>m.roadSurface==='road'), paint=mats.find(m=>m.roadSurface==='mark');
assert.equal(road.normal,paint.normal);
assert.equal(road.base,paint.base);
assert.equal(paint.type,'Surface');
assert.notEqual(optics.head,optics.tail);
const asset=read('runtime/fx/wtyre.pcm');
assert.equal(asset.length,33120*2);
assert(asset.some(b=>b!==0));
function sections(id) {
  const file=read('meshes/'+id+'.p35'), rows=[];
  let off=12;
  for(let i=0;i<file.readUInt32LE(8);++i) {
    rows.push(file.readUInt32LE(off));
    off+=12+file.readUInt32LE(off+4)*36+file.readUInt32LE(off+8)*4;
  }
  assert.equal(off,file.length);
  return rows;
}
let bulbs=0, lenses=0;
for(const [key,material] of Object.entries(optics)) {
  const choices=slots.find(s=>s.id===key+'light').options;
  for(const item of choices) {
    const ids=sections(item.mesh);
    assert.equal(ids.filter(i=>i===material).length,1,item.mesh);
    assert(!ids.includes(world.streetLens));
    ++bulbs;
  }
}
assert.equal(bulbs,14);
for(const tile of world.tiles) for(const key of [tile.mesh,tile.deco].filter(Boolean)) {
  if(sections(key).includes(world.streetLens)) ++lenses;
}
assert(lenses>30);
const lights=world.tiles.flatMap(t=>t.lights);
const starts=world.starts.map(s=>s.position.slice(0,2));
assert(starts.every(([x,y])=>lights.some(([a,b])=>Math.hypot(x-a,y-b)<4300)));
console.log('Харовск, светильники в',lenses,'моделях, варианты оптики',bulbs);
if(process.argv[2]) {
  const samples=[...starts];
  for (const road of world.roads) {
    for(let j=1;j<road.length;j++) {
      const [x,y]=road[j-1],dx=road[j][0]-x,dy=road[j][1]-y;
      const count=Math.max(1,Math.ceil(Math.hypot(dx,dy)/400));
      for(let k=0;k<count;k++) samples.push([x+dx*k/count,y+dy*k/count]);
    }
  }
  const input=[lights.length,...[...lights,...samples].map(v=>v.join(' '))].join('\n')+'\n';
  console.log(execFileSync(process.argv[2],[],{input,encoding:'utf8'}).trim());
}
