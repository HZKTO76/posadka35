// node tools/test/unreal-soft.mjs [каталог PosadkaData]
import assert from 'node:assert/strict';
import { readFileSync, mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { createRequire } from 'node:module';
import { join } from 'node:path';
import { Group } from 'three';
import { Car } from '../../js/car.js';
import { Soft, NX, NY, NZ } from '../../js/soft.js';
import { writeMotorMeshes } from '../unreal/motor.mjs';
import { deformable, refine } from '../unreal/refine.mjs';

const dir=process.argv[2] || 'unreal/Content/PosadkaData';
const bytes=readFileSync(join(dir,'runtime','saray.soft'));
const data=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
assert.equal(bytes.toString('latin1',0,4),'P35S');
assert.equal(data.getUint32(4,true),1);
const nodes=data.getUint32(8,true), beams=data.getUint32(12,true);
assert.deepEqual([NX,NY,NZ,nodes,beams],[7,5,20,700,8363]);
assert.equal(bytes.length,16+16*nodes+32*beams);

// Проверяем экспорт независимым экземпляром игровой машины, с кузовом и колёсами.
const {createCanvas}=createRequire(new URL('../unreal/package.json',import.meta.url))('@napi-rs/canvas');
globalThis.document={createElement:()=>createCanvas(300,150)};
const car=new Car('sarai',{hero:true,rims:'steel',color:'#778899'},true);
const soft=new Soft(car,new Group());
assert.equal(soft.wh.length,4);
assert.equal(soft.nb,beams);
assert.equal(soft.r0.length,3*nodes);
assert.equal(soft.h,1/2200);

function checkFloat(offset,value) {
  const actual=data.getFloat32(offset,true);
  assert(Number.isFinite(actual),'Некорректное число по смещению '+offset);
  assert.equal(actual,Math.fround(value),'Расхождение с Soft по смещению '+offset);
  return actual;
}
let mass=0;
const points=[];
for (let i=0;i<nodes;i++) {
  const p=16+i*16;
  points.push([0,1,2].map(k=>checkFloat(p+4*k,soft.r0[3*i+k])));
  const m=checkFloat(p+12,soft.m[i]);
  assert(m>0);
  mass+=m;
}
assert(Math.abs(mass+22*soft.wh.length-car.T.m)<1e-4);
const links=new Set(), axes=[0,0,0,0];
for (let i=0;i<beams;i++) {
  const p=16+16*nodes+32*i;
  const a=data.getUint16(p,true), b=data.getUint16(p+2,true);
  assert(a<b && b<nodes && a===soft.A[i] && b===soft.B[i]);
  assert(!links.has(a*nodes+b),'Повтор балки '+i);
  links.add(a*nodes+b);
  const [k,l0,y,kn,cd,ax,kb]=['K','L0','Y','KN','CD','AX','KB'].map((field,j)=>
    checkFloat(p+4+4*j,soft[field][i]));
  assert(k>0 && y>0 && y<1 && kn>1 && cd>0 && kb>0);
  assert(Math.abs(l0-Math.hypot(...points[a].map((v,k)=>v-points[b][k])))<1e-6);
  assert.equal(ax,Math.max(0,[0,1,NX,NX*NY].indexOf(b-a)));
  axes[ax]++;
}
assert.deepEqual(axes.slice(1),[(NX-1)*NY*NZ,NX*(NY-1)*NZ,NX*NY*(NZ-1)]);
console.log('Решётка «Сарая» совпадает с Soft', {nodes,beams,massKg:mass.toFixed(3),bytes:bytes.length});

// Две грани делят диагональ. У внутренних рёбер должны быть две смежные
// грани, включая участки, которые после деления оказались короче 13 см.
function checkSubdivision() {
  const v=Buffer.alloc(4*36), f=Buffer.alloc(6*4);
  for (const [i,[x,y]] of [[0,0],[48,0],[48,32],[0,32]].entries()) {
    const p=i*36;
    v.writeFloatLE(x,p); v.writeFloatLE(y,p+4); v.writeFloatLE(1,p+20);
    v.writeFloatLE(x/48,p+24); v.writeFloatLE(y/32,p+28);
    v.set([x*4,y*5,30,255],p+32);
  }
  [0,1,2,2,3,0].forEach((k,i)=>f.writeUInt32LE(k,i*4));
  const mixed=Buffer.from(v);
  for(let i=0;i<4;i++) mixed.fill(i===0 ? 0 : 60,i*36+32,i*36+35);
  mixed[35]=0;
  const [boundary]=refine(mixed,f);
  for(let p=0;p<boundary.length;p+=36)
    assert.equal(boundary[p+35],boundary[p+32]>=9 ? 255 : 0,"Маска окраски на краю вставки");
  const [verts,faces]=refine(v,f), shared=new Map();
  const xy=[];
  for (let p=0;p<verts.length;p+=36) {
    const x=verts.readFloatLE(p),y=verts.readFloatLE(p+4);
    xy.push([x,y]);
    assert.equal(verts.readFloatLE(p+20),1);
    assert.equal(verts.readFloatLE(p+24),x/48);
    assert.equal(verts.readFloatLE(p+28),y/32);
    assert.deepEqual([...verts.subarray(p+32,p+36)],[x*4,y*5,30,255]);
  }
  let area=0;
  for (let p=0;p<faces.length;p+=12) {
    const tri=[0,4,8].map(k=>faces.readUInt32LE(p+k));
    const [[x,y],[u,w],[a,b]]=tri.map(i=>xy[i]);
    const cross=(u-x)*(b-y)-(w-y)*(a-x);
    assert(cross>0);
    area+=cross/2;
    for (let j=0;j<3;j++) {
      const i=tri[j],k=tri[(j+1)%3];
      const key=Math.min(i,k)+':'+Math.max(i,k);
      shared.set(key,(shared.get(key)||0)+1);
    }
  }
  assert.equal(area,48*32);
  for (const [key,count] of shared) {
    const [[x,y],[u,w]]=key.split(':').map(k=>xy[k]);
    const boundary=(x===u && (x===0 || x===48)) || (y===w && (y===0 || y===32));
    assert.equal(count,boundary?1:2,'Разрыв по ребру '+key);
  }
}
checkSubdivision();
for (const id of ['saray','saray_tuned','mod_disc_1','mod_caliper_1','mod_rims_1','mod_tyre_1'])
  assert(!deformable(id),id);
const stats=JSON.parse(readFileSync(join(dir,'stats.json')));
const names=Object.keys(stats).filter(deformable);
const {custom}=JSON.parse(readFileSync(join(dir,'runtime/world.json'))).vehicles[0];
const {boost,air}=custom.motor;
const modules=new Set([...boost,...air]);
assert.equal(modules.size,8);
for (const key of ['saray_base','mod_hood_6',...modules]) assert(names.includes(key),key);
const materials=JSON.parse(readFileSync(join(dir,'materials.json')));
// Размер и число вершин не выявят изменение только цвета, рельефа или
// крепления. Повторяем малый экспорт в отдельной папке и проверяем все байты.
const scratch=mkdtempSync(join(tmpdir(),'p35-motor-'));
try {
  const sample=await writeMotorMeshes(scratch,materials,custom);
  assert.deepEqual(sample.motor,custom.motor);
  for (const name of ['mod_hood_6',...modules]) {
    const mesh=join('meshes',name+'.p35');
    assert(readFileSync(join(dir,mesh)).equals(readFileSync(join(scratch,mesh))),
      name+' устарел. Обновите через node tools/unreal/export.mjs --motor-only');
  }
} finally {
  delete globalThis.document;
  rmSync(scratch,{recursive:true,force:true});
}
let maxEdge=0, triangles=0, motor=0;
for (const name of names) {
  let fixed=0, flexible=0;
  const file=readFileSync(join(dir,'meshes',name+'.p35'));
  assert.equal(file.toString('latin1',0,4),'P35M');
  const totals={vertices:0,triangles:0,sections:file.readUInt32LE(8)};
  let p=12;
  for (let i=0;i<totals.sections;i++) {
    const surface=materials[file.readUInt32LE(p)].type==='Surface';
    if (modules.has(name)) assert(surface,name+' — ожидается M_CrashSurface');
    const nv=file.readUInt32LE(p+4),ni=file.readUInt32LE(p+8);
    p+=12;
    assert(nv>=3 && ni>=3 && ni%3===0);
    totals.vertices+=nv;
    totals.triangles+=ni/3;
    const vertices=p;
    p+=36*nv;
    for (let j=0;j<ni;j+=3,p+=12) {
      const [a,b,c]=[0,4,8].map(k=>vertices+file.readUInt32LE(p+k)*36);
      assert(Math.max(a,b,c)<vertices+nv*36,name);
      if (surface) {
        const mask=file[a+35];
        assert((mask===255 || mask===0) && mask===file[b+35] && mask===file[c+35],name+' — разрыв крепления мотора');
        if (!mask) fixed++;
        else flexible++;
      }
      const diff=(i,j)=>[0,4,8].map(k=>file.readFloatLE(i+k)-file.readFloatLE(j+k));
      const [x,y,z]=diff(a,b),[u,w,t]=diff(b,c);
      assert(x*w!==y*u || y*t!==z*w || z*u!==x*t,'Нулевая площадь в '+name);
      maxEdge=Math.max(maxEdge,Math.hypot(x,y,z),Math.hypot(u,w,t),Math.hypot(x+u,y+w,z+t));
    }
  }
  // Выпуск и привод следуют за мотором. Воздуховод и фильтр гнутся с рамкой.
  if (name==='mod_hood_6' || boost.includes(name)) {
    assert(fixed>300 && flexible>300,name+' — потеряно разделение жёсткой и гибкой частей');
    motor+=fixed;
  } else {
    assert.equal(fixed,0,name+' — постороннее крепление к опорам мотора');
    if (air.includes(name)) assert.equal(flexible,totals.triangles,name);
  }
  assert(maxEdge<=13+1e-6,'Ребро длиннее 13 см в '+name);
  assert.equal(p,file.length);
  assert.deepEqual(totals,stats[name],name);
  triangles+=totals.triangles;
}
console.log('Геометрия мягкого кузова',{models:names.length,triangles,maxEdgeCm:maxEdge,motor,modules:modules.size});
