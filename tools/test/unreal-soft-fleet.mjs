// c++ -std=c++20 -O2 unreal/Tests/SoftFleet.cpp -o SoftFleet
// node tools/test/unreal-soft-fleet.mjs ./SoftFleet [каталог PosadkaData]
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {readFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {join} from 'node:path';
import {Group} from 'three';
import {Car,TYPES} from '../../js/car.js';
import {Soft,NX,NY,NZ} from '../../js/soft.js';

const [program='./SoftFleet',root='unreal/Content/PosadkaData']=process.argv.slice(2);
const runtime=join(root,'runtime');
const {vehicles}=JSON.parse(readFileSync(join(runtime,'world.json')));
assert.deepEqual(vehicles.map(v=>v.type),Object.keys(TYPES));
assert.equal(vehicles.length,7);
assert.deepEqual([NX,NY,NZ],[7,5,20]);
const {createCanvas}=createRequire(new URL('../unreal/package.json',import.meta.url))('@napi-rs/canvas');
globalThis.document={createElement:()=>createCanvas(300,150)};

for (const {type,body} of vehicles) {
  assert.equal(body,type==='sarai'?'saray':type);
  const bytes=readFileSync(join(runtime,body+'.soft'));
  assert.equal(bytes.toString('ascii',0,4),'P35S');
  assert.equal(bytes.readUInt32LE(4),1);
  const nodes=bytes.readUInt32LE(8), beams=bytes.readUInt32LE(12);
  assert.deepEqual([nodes,beams,bytes.length],[700,8363,16+700*16+8363*32]);
  // Полная игровая машина с подвеской, независимо от облегчённого экспортёра.
  const car=new Car(type,{hero:true,rims:'steel',color:'#778899'},true);
  const soft=new Soft(car,new Group());
  assert.equal(soft.nb,beams);
  assert.equal(soft.r0.length,3*nodes);
  assert.equal(soft.wh.length,4);
  function check(p,value) {
    const actual=bytes.readFloatLE(p);
    assert(Number.isFinite(actual) && actual===Math.fround(value),body+' смещение '+p);
    return actual;
  }
  let kg=soft.wh.length*22;
  for (let i=0;i<nodes;++i) {
    const p=16+16*i;
    for(let j=0;j<3;++j) check(p+4*j,soft.r0[3*i+j]);
    kg+=check(p+12,soft.m[i]);
  }
  assert(Math.abs(kg-car.T.m)<.001,body+' масса');
  const fields=['K','L0','Y','KN','CD','AX','KB'];
  for (let i=0;i<beams;++i) {
    const p=16+nodes*16+32*i;
    assert.equal(bytes.readUInt16LE(p),soft.A[i]);
    assert.equal(bytes.readUInt16LE(p+2),soft.B[i]);
    fields.forEach((key,j)=>check(p+4+4*j,soft[key][i]));
  }
}
console.log('Совпадают с js/soft.js все 7 решёток P35S, по 700 узлов и 8363 балки.');
execFileSync(program,[runtime],{stdio:'inherit'});
