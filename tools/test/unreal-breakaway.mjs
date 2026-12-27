// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/Panels.cpp -o Panels
// node tools/test/unreal-breakaway.mjs ./Panels [путь к PosadkaData]
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {readFileSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {TYPES} from '../../js/car.js';

const [,,binary,dir='unreal/Content/PosadkaData']=process.argv;
assert(binary,'Укажите путь к собранному тесту Panels');
const read=file=>readFileSync(join(dir,file));
const {vehicles}=JSON.parse(read('runtime/world.json'));
const rows=JSON.parse(read('materials.json'));
const runs=execFileSync(resolve(binary),[join(dir,'runtime'),'--source-geometry'],{encoding:'utf8'}).trim().split(/\r?\n/);
assert.equal(vehicles.length,7);
assert.equal(runs.length,vehicles.length);

function geometry(body,part){
  const raw=read('panels/'+body+'_'+part+'.p35');
  assert.equal(raw.toString('ascii',0,4),'P35M');
  assert.equal(raw.readUInt32LE(4),1);
  const n=raw.readUInt32LE(16);
  if(part===1)assert.equal(rows[raw.readUInt32LE(12)].type,'Paint');
  assert(n>=3 && raw.length>=24+36*n);
  return Array.from({length:n},(_,i)=>{
    const p=24+36*i;
    return [-raw.readFloatLE(p+4)*.01,raw.readFloatLE(p+8)*.01,raw.readFloatLE(p)*.01];
  });
}

function near(a,b,tol=.00001){
  assert(Math.abs(a-b)<tol,a+' ≠ '+b);
}

// P35M здесь исходные. После формовки кромки «Самары» проверяет SamaraEdges.
// Проверяются также оба конца бамперов относительно точек фиксации у арок.
for(const [i,{type,body}] of vehicles.entries()){
  const [name,...values]=runs[i].split(/\s+/);
  assert.equal(name,body);
  assert.equal(values.length,8);
  const [nose,hinge,height,lip,width,crush,sparks,fractures]=values.map(Number);
  const T=TYPES[type];
  near(nose,T.L/2);
  near(hinge,T.cab[0]-.02);
  near(lip,T.nose-.024);
  const hood=geometry(body,1);
  near(Math.min(...hood.map(p=>p[2])),hinge);
  near(Math.max(...hood.map(p=>p[2])),nose);
  near(Math.min(...hood.map(p=>p[1])),lip);
  for(const side of [-1,1]){
    near(Math.max(...hood.map(p=>side*p[0])),width,.001);
    const pin=hood.filter(([x,,z])=>Math.abs(z-hinge)<.0001&&Math.abs(x-side*.77*width)<.035);
    assert(pin.length,body+' — нет вершины у петли');
    for(const [,y] of pin)near(height,y,.012);
  }
  for(const sign of [1,-1]){
    const bumper=geometry(body,sign>0?2:3);
    for(const side of [-1,1]){
      assert(bumper.some(([x,y,z])=>x*side>.75&&y<.52&&Math.abs(z*sign-(nose-.30))<.11),body+' — угол бампера');
      assert(bumper.some(([x,y,z])=>x*side>.22&&x*side<.56&&y<.50&&z*sign>nose),body+' — центр бампера');
    }
  }
  const grille=geometry(body,7);
  const edge=Math.max(...grille.map(([x])=>x));
  const low=Math.min(...grille.map(([,y])=>y));
  const high=Math.max(...grille.map(([,y])=>y));
  assert(low>.5&&high<T.nose&&edge>.21&&edge<.39);
  for(const sign of [1,-1]){
    const head=geometry(body,sign>0?5:6),wing=geometry(body,sign>0?8:9);
    const corner=wing.filter(([x,y,z])=>x*sign>.59&&y>.55&&z>nose-.19);
    assert(corner.length>20&&head.every(([x,y,z])=>x*sign>=edge-.015&&y>low-.055&&z>nose-.15));
    assert(wing.some(([x,y,z])=>x*sign>.74&&y>.56&&Math.abs(z-T.wb/2-.06)<.1));
    assert(wing.some(([x,y,z])=>x*sign>.61&&Math.abs(y-height)<.03&&Math.abs(z-hinge)<.04));
  }
  assert(crush>.1&&crush<2.25&&Number.isInteger(sparks)&&sparks>0&&sparks<=32);
  assert(Number.isInteger(fractures)&&fractures>0&&fractures<read('runtime/'+body+'.soft').readUInt32LE(12));
  console.log(body,'— разорвано балок',fractures,'при 33 м/с, смещение узла через 0,2 с',(crush*100).toFixed(1),'см');
}
console.log('Лампы, крылья, решётка, капот, бамперы, разрывы, инерция и ремонт проверены на',runs.length,'машинах.');
