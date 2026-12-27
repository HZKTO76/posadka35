// node tools/test/unreal-drive-rims.mjs [путь к PosadkaData]
// Сопоставляем WebGL-геометрию обоих бортов с каждым исходным P35M.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {gzipSync,gunzipSync} from 'node:zlib';
import * as Three from 'three';
import {packRims,rimLibrary} from '../unreal/drive_rims.mjs';

const read=p=>readFileSync(join(process.argv[2]||'unreal/Content/PosadkaData',p));
const rows=JSON.parse(read('materials.json'));
const {vehicles}=JSON.parse(read('runtime/world.json'));
const custom=vehicles[0].custom;
const packed=JSON.stringify(packRims(custom,read,b=>gzipSync(b,{level:5}).toString('base64')));
const bytes=Buffer.byteLength(packed);
assert(bytes<22*1024*1024);
const pack=JSON.parse(packed);
const source={};
const expected=new Set();
for(const [id,n] of Object.entries({rims:23,tyre:11,disc:4,caliper:4,rimFace:15,rimLip:15,rimSize:4})){
  const options=source[id]=[...custom.slots,...custom.wheelMenu].find(o=>o.id===id).options;
  assert.equal(pack.slots[id].length,n);
  options.forEach((o,i)=>{
    for(const k of ['name','brand','price','description','color'])assert.equal(pack.slots[id][i][k],o[k]);
    if(o.color)assert.match(o.color,/^[a-f\d]{6}$/i);
    if(o.bySize)for(const name of o.bySize.flat())expected.add(name);
  });
}
assert.deepEqual(pack.sizes,custom.sizes);
assert.deepEqual(pack.hubOffsets,custom.hubOffsets);

let decodes=0,loads=0;
const unzip=async s=>{
  decodes++;
  const b=gunzipSync(Buffer.from(s,'base64'));
  return b.buffer.slice(b.byteOffset,b.byteOffset+b.byteLength);
};
const png=new Map(Object.entries(pack.images).map(([key,url])=>{
  assert.equal(url,'data:image/png;base64,'+read('textures/'+key+'.png').toString('base64'));
  return [url,key];
}));
class TextureLoader {
  async loadAsync(url){
    loads++;
    const t=new Three.Texture();
    t.name=png.get(url);
    assert(t.name);
    return t;
  }
}
const mats=rows.map((r,i)=>{
  const m=new Three.MeshStandardMaterial({vertexColors:true,roughness:r.roughness,metalness:r.metallic});
  m.name='MI_'+i;
  if(r.type==='Cutout'){m.alphaTest=.35;m.side=Three.DoubleSide}
  return m;
});
const lib=Function('return ('+rimLibrary.toString()+')')()({...Three,TextureLoader},pack,unzip,mats);
function build(vehicle){
  const car=new Three.Group();
  const wheels=vehicle.wheels.map(({position:[x,y,z],model})=>{
    const w=new Three.Group();
    w.add(new Three.Mesh(new Three.BufferGeometry(),mats[1]));
    w.position.set(-y*.01,z*.01,x*.01);
    w.name=model;car.add(w);return w;
  });
  return {car,wheels};
}
const checked=new Set(),geometries=new Map(),paints=new Map();
let vertices=0,triangles=0,worst=0,worstNormal=0;
function inspect(group,name,setup){
  for(const {geometry:g,material:m} of group.children){
    const id=Number(m.name.slice(3)),row=rows[id];
    assert.equal(m.roughness,row.roughness);
    assert.equal(m.metalness,row.metallic);
    const slot=row.type==='RimFace'?'rimFace':row.type==='RimLip'?'rimLip':null;
    const shade=slot?setup[slot]:0;
    if(slot){
      assert.equal(m.side,Three.DoubleSide);
      const tone=shade?new Three.Color(parseInt(source[slot][shade].color,16)):new Three.Color(...row.rimColor);
      assert(m.color.equals(tone));
      assert.notEqual(m,mats[id]);
    }
    if(row.base){
      assert.equal(m.map.name,row.base);
      assert.equal(m.map.colorSpace,Three.SRGBColorSpace);
      assert.equal(m.map.wrapS,Three.RepeatWrapping);
      assert.equal(m.map.wrapT,Three.RepeatWrapping);
      if(row.type==='Cutout')assert.equal(m.alphaTest,.35);
    }
    const key=id+'/'+shade;
    if(paints.has(key))assert.equal(paints.get(key),m);
    paints.set(key,m);
    const model=name+'/'+id;
    if(geometries.has(model))assert.equal(geometries.get(model),g);
    geometries.set(model,g);
  }
  if(checked.has(name))return;
  checked.add(name);
  const b=read('meshes/'+name+'.p35');
  assert.equal(group.children.length,b.readUInt32LE(8));
  const sign=Math.cos(group.rotation.y);
  let p=12;
  for(const mesh of group.children){
    const id=b.readUInt32LE(p),n=b.readUInt32LE(p+4),k=b.readUInt32LE(p+8);
    p+=12;
    const g=mesh.geometry;
    const {position,normal,color,uv}=g.attributes;
    assert.equal(mesh.material.name,'MI_'+id);
    assert.equal(position.count,n);
    assert.equal(g.index?.count||position.count,k);
    assert.equal(!!uv,!!rows[id].base);
    assert(color.normalized&&normal.normalized&&mesh.castShadow&&mesh.receiveShadow);
    for(let i=0;i<n;i++,p+=36){
      for(let a=0;a<3;a++){
        const j=3*i+a,s=a===0?-sign:a===1?1:sign,q=p+(a+1)%3*4;
        worst=Math.max(worst,Math.abs(position.array[j]*s-.01*b.readFloatLE(q)));
        worstNormal=Math.max(worstNormal,Math.abs(s*normal.array[j]/32767-b.readFloatLE(q+12)));
        if(color.array[j]!==b[p+32+a])assert.fail('RGB '+name);
      }
      if(uv){
        assert.equal(uv.array[2*i],b.readFloatLE(p+24));
        assert.equal(uv.array[2*i+1],Math.fround(1-b.readFloatLE(p+28)));
      }
    }
    for(let i=0;i<k;i++,p+=4)if((g.index?.array[i]??i)!==b.readUInt32LE(p))assert.fail('Индексы '+name);
    vertices+=n;triangles+=k/3;
  }
  assert.equal(p,b.length);
}

const test=build(vehicles[0]);
lib.sync(test);
assert.equal(decodes+loads,0);
assert(await lib.apply(test,null));
assert.equal(decodes+loads,0);
const old=lib.apply(test,{rims:10,tyre:3});
const fresh=lib.apply(test,null);
assert(await fresh);
assert.equal(await old,false);
assert(test.wheels.every(w=>w.children.length===1));
assert(decodes>0&&decodes<pack.chunks.length&&loads>0&&loads<png.size);
await assert.rejects(lib.apply(test,{rimSize:4}),RangeError);
await assert.rejects(lib.apply(test,{rims:1}, {rimFace:-1}),RangeError);
assert(test.wheels.every(w=>w.children.length===1));

const choice=(rims,rimSize)=>({rims,rimSize,tyre:rims%11,disc:rims%4,caliper:(rims+1)%4,
  rimFace:rims%15,rimLip:(rims+rimSize+8)%15});
for(let i=0;i<23;i++)for(let size=0;size<4;size++){
  const a=choice(i,size),b=choice((i+9)%23,3-size);
  assert(await lib.apply(test,a,b));
  test.wheels.forEach((w,k)=>w.rotation.set(1.119*i+3*k,.117*(k+1),0,'YXZ'));
  lib.sync(test);
  test.wheels.forEach((w,k)=>{
    const cfg=k<2?a:b,hub=w.getObjectByName('hub');
    const offset=cfg.rims===1?-.016:cfg.rims===10?-.031:0;
    assert(Math.abs(hub.position.x-offset*(k%2?-1:1))<1e-10);
    const heading=new Three.Quaternion().setFromAxisAngle(new Three.Vector3(0,1,0),w.rotation.y);
    assert(hub.getWorldQuaternion(new Three.Quaternion()).angleTo(heading)<1e-6);
    for(const id of ['rims','tyre','disc','caliper']){
      const group=w.getObjectByName(id);
      assert.equal(group.parent,id==='rims'||id==='tyre'?w:hub);
      inspect(group,source[id][cfg[id]].bySize[cfg.rimSize][k],cfg);
    }
  });
}
assert.deepEqual(checked,expected);
assert(worst<.0000051&&worstNormal<.0000154,'Неточное совпадение геометрии '+worst+' '+worstNormal);
assert.equal(decodes,pack.chunks.length);
assert.equal(loads,png.size);
assert(paints.size<=Object.keys(pack.materials).length+4*14);
const before=decodes+loads;
assert.equal(vehicles.length,7);
for(const v of vehicles){
  const obj=build(v),stock=obj.wheels.map(w=>w.children[0]);
  const setup=choice(4,2);
  assert(await lib.apply(obj,null,setup));
  const rear=obj.wheels[2].children[0];
  assert.equal(obj.wheels[0].children[0],stock[0]);
  assert.notEqual(rear,stock[2]);
  assert(await lib.apply(obj,setup));
  assert.equal(obj.wheels[2].children[0],rear);
  assert(await lib.apply(obj,null));
  obj.wheels.forEach((w,i)=>{
    assert.equal(w.children.length,1);
    assert.equal(w.children[0],stock[i]);
    const [x,y,z]=v.wheels[i].position;
    assert.deepEqual(w.position.toArray(),[-y*.01,z*.01,x*.01]);
  });
}
assert.equal(decodes+loads,before);
assert(mats.every(m=>m.color.getHex()===0xffffff&&!m.map));
console.log('Заезд, колёса:',checked.size,'P35M,',vertices,'вершин,',triangles,'треугольников,',
  decodes,'секций,',loads,'PNG,',paints.size,'материалов, погрешность до',(worst*1000).toFixed(4),'мм,',
  (bytes/1048576).toFixed(2),'МиБ. Проверено машин:',vehicles.length);
