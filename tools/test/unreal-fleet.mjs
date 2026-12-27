// c++ -std=c++20 -O2 unreal/Tests/Fleet.cpp -o Fleet
// node tools/test/unreal-fleet.mjs ./Fleet [путь к PosadkaData]
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {TYPES} from '../../js/car.js';
import {GCar,STP} from '../../js/phys.js';

const [program='./Fleet',root='unreal/Content/PosadkaData']=process.argv.slice(2);
const {vehicles}=JSON.parse(readFileSync(join(root,'runtime/world.json')));
assert.deepEqual(vehicles.map(v=>v.type),Object.keys(TYPES));
const input=vehicles.map(v=>v.wheels.map(w=>w.position.slice(0,2).map(cm=>cm/100).join(' ')).join(' ')).join('\n');
const rows=execFileSync(program,['--dump'],{input,encoding:'utf8'}).trim().split(/\r?\n/);
assert.equal(rows.length,7);
const near=(a,b,label)=>assert(Math.abs(a-b)<1e-10,label+' '+a+' != '+b);
const runs=vehicles.map(({type,name,radius,wheels},i)=>{
  const [id,...data]=rows[i].split(' ');
  const [kg,hp,scale,wb,r,top,grip,front,sprint,max,brake,left,right]=data.map(Number);
  assert.equal(type,id);
  const T=TYPES[type];
  assert.equal(T.name,name);
  assert.deepEqual([kg,hp,wb,top,grip,front],[T.m,T.pw,T.wb,T.top,T.grip,+(T.drv==='f')],type);
  // Множители GCar по умолчанию, героя из game.js и патруля из ai.js.
  assert.equal(scale,type==='sarai'?1.62:T.police?1.75:1.5);
  near(r*100,radius,type+' радиус');
  assert.equal(wheels.length,4);
  const W4=wheels.map(({front,left,position:[x,y]},k)=>{
    assert.equal(front,k<2);
    assert.equal(left,k%2===0);
    assert.equal(x>0,front);
    assert.equal(y<0,left);
    return {x:y/100,z:x/100};
  });
  for(let j=0;j<2;j++){
    near(W4[j].z-W4[j+2].z,wb,type+' база');
    const angle=GCar.prototype.wheelAngle.call({T,W4,speed:0},j,.54);
    near([left,right][j],angle,type+' поворот');
  }
  near(sprint/STP,Math.round(sprint/STP),type+' шаг');
  assert(sprint>0 && sprint<15 && max>100 && max<=T.top*3.6 && brake>0);
  return {type,sprint,max,brake};
});
assert.equal(new Set(runs.map(r=>r.sprint)).size,7);
assert(runs[6].sprint<runs[4].sprint && runs[6].max>runs[4].max);
for(const r of runs)console.log(r.type,r.sprint.toFixed(3)+' с',r.max.toFixed(1)+' км/ч',r.brake.toFixed(2)+' м');
