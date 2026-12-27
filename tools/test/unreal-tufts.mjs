// Проверка автономного экспорта, а с аргументом — ещё и содержимого PosadkaData.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {Vector3} from 'three';
import {Writer} from '../unreal/mesh.mjs';
import {tufts} from '../unreal/tufts.mjs';

const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'posadka-tufts-'));
const file=(root,key)=>fs.readFileSync(path.join(root,'meshes',key+'.p35'));
const vec=(b,i)=>new Vector3(b.readFloatLE(i),b.readFloatLE(i+4),b.readFloatLE(i+8));
const shipped=process.argv[2];
const materials=shipped && JSON.parse(fs.readFileSync(path.join(shipped,'materials.json')));
const inspect=(key,b,kind)=>{
  assert.equal(b.toString('ascii',0,4),'P35M');
  assert.equal(b.readUInt32LE(4),1);
  assert.equal(b.readUInt32LE(8),1); // Одна секция на все детали экземпляра.
  const n=b.readUInt32LE(16),ni=b.readUInt32LE(20),start=24+36*n;
  assert.equal(b.length,start+4*ni);
  assert.equal(ni%3,0);
  const count=ni/3;
  assert(count>=[100,100,100,100,450,20][kind] && count<=[200,200,200,200,900,40][kind]);
  const points=[],normals=[],tones=new Set();
  let maxZ=-Infinity,minZ=Infinity,radius=0,topCount=0,base=0,bright=0,foot=0;
  for(let i=0;i<n;i++){
    const at=24+i*36,p=vec(b,at),normal=vec(b,at+12);
    assert(Math.abs(normal.length()-1)<1e-5);
    const [r,g,blue,a]=b.subarray(at+32,at+36);
    assert.equal(a,255);
    tones.add(65536*r+256*g+blue);
    maxZ=Math.max(maxZ,p.z);
    minZ=Math.min(minZ,p.z);
    radius=Math.max(radius,Math.hypot(p.x,p.y));
    points.push(p);normals.push(normal);
    if (p.z<0) {foot+=g;base++;}
    if (p.z>[15,15,15,32,62,1][kind]) {bright+=g;topCount++;}
  }
  assert(tones.size>(kind===5?8:40));
  assert(minZ<-.25 && minZ>=-6 && radius>28 && radius<57);
  assert(maxZ>=[22,22,22,40,85,1][kind] && maxZ<=[38,38,38,70,115,6][kind]);
  assert(bright/topCount>1.35*foot/base);
  const index=i=>b.readUInt32LE(start+i*4);
  const paired=points.map((p,i)=>points.some((q,j)=>normals[i].dot(normals[j])<-.9999 &&
    p.distanceTo(q)<.03));
  let doubled=0;
  for(let i=0;i<ni;i+=3){
    const a=index(i),c=index(i+1),d=index(i+2);
    assert(a<n && c<n && d<n);
    // Координаты UE левосторонние, порядок вершин P35M исходный.
    const face=points[d].clone().sub(points[a]).cross(points[c].clone().sub(points[a]));
    assert(face.length()>1e-5);
    face.normalize();
    for(const k of [a,c,d]) assert(face.dot(normals[k])>.15);
    if(paired[a] && paired[c] && paired[d]) doubled++;
  }
  if(kind!==5) assert(doubled>count*(kind===4 ? .63 : .84));
  console.log(key,count,'треуг., высота',maxZ.toFixed(1),'см, радиус',radius.toFixed(1),'см');
};
try{
  const writer=new Writer(tmp,{mats:{}});
  const names=tufts(writer);
  assert.deepEqual(names,Array.from({length:6},(_,i)=>'tuft_'+i));
  for(const [kind,name] of names.entries()){
    const bytes=file(tmp,name);
    const row=writer.materials[bytes.readUInt32LE(12)];
    assert(row.type==='Surface' && !row.base && !row.normal && row.opacity===1 && !row.metallic && row.roughness>.65);
    inspect(name,bytes,kind);
    if(shipped) {
      const packed=file(shipped,name);
      assert.deepEqual(materials[packed.readUInt32LE(12)],row);
      assert(bytes.subarray(16).equals(packed.subarray(16)),name+' отличается от автономного экспорта');
    }
  }
}finally{
  fs.rmSync(tmp,{recursive:true,force:true});
}
