// Подаём данные той же мастерской в C++ без библиотеки JSON и без редактора Unreal.
// node tools/test/unreal-style.mjs /tmp/style [путь к PosadkaData] [rims 1 preview]
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
const [, , program, dir='unreal/Content/PosadkaData', ...args] = process.argv;
const hero=JSON.parse(fs.readFileSync(path.join(dir,'runtime/world.json'))).vehicles[0];
const {menu,slots,track,hubOffsets,wheelMenu}=hero.custom;
const schema=[];
const put=(...row)=>schema.push(row.join(' '));
const pairs=table=>Object.entries(table||{}).filter(([key])=>key!=='kit').flat().join(' ');
const str=JSON.stringify;
const atlas=fs.readFileSync(path.join(dir,'textures/t_brands.png'));
assert.deepEqual([atlas.readUInt32BE(16),atlas.readUInt32BE(20)],[2048,1792]);
put('preset',pairs(hero.tuning[0].parts));
for(const i of [1,3])put('center',Math.floor(i/2),...hero.wheels[i].position);
for(const {axle,offset,when} of [...track,...hubOffsets])put('offset',axle??-1,offset,pairs(when));
for(const {id,name,options,axles} of [...menu,...slots,...wheelMenu]) {
  put('slot',id,str(name));
  for(const v of axles||[])put('view',v.yaw,v.pitch,v.dist,...v.t,v.duration);
  for(const o of options){
    put('option',str(o.name),str(o.brand),str(o.description),o.price,o.logo??-1,str(o.color||''),str(o.mesh||''),pairs(o.parts));
    if(o.finish)put('finish',...o.finish);
    if(o.atlas)put('wrap',str(o.atlas),str(o.thumb),o.panels);
    if(o.pin)put('pin',...o.pin);
    for(const size of o.bySize||[])put(o.hubs?"hub":"wheel",...size);
    for(const fit of o.fits||[])put('fit',str(fit.mesh),pairs(fit.when));
  }
}
if(args[0]==='--layers') {
  for(const s of hero.custom.stickers) put('stamp',s.id,+s.lettering,s.width,s.height,str(s.group),str(s.name));
}
if(program==='--fixture') {
  console.log(schema.join('\n'));
} else {
  const result=spawnSync(program,args,{input:schema.join('\n'),stdio:['pipe','inherit','inherit']});
  if(result.error)throw result.error;
  process.exitCode=result.status??1;
}
