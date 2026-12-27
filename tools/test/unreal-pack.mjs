// Проверка готового экспорта без Unreal. Проверяем также реальные треугольники под каждой ступицей.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { checkCatalog } from './unreal-catalog.mjs';
const root=process.argv[2]||'unreal/Content/PosadkaData';
const read=name=>fs.readFileSync(path.join(root,name));
const json=name=>JSON.parse(read(name+'.json'));
const data=json('runtime/world'),materials=json('materials'),stats=json('stats'),osm=json('osm');
assert.equal(data.version,1);
assert.equal(osm.E.length,data.roads.length);
assert.equal(data.roads.length,299);
assert.equal(data.vehicles.length,7);
assert.equal(data.poi.filter(p=>p.id==='гараж').length,1);
assert(data.roads.every(road=>road.length>=2&&road.every(p=>p.length===2&&p.every(Number.isFinite))));
const reference=new Set([data.garage,'signal_head','signal_red','signal_yellow','signal_green']);
assert.deepEqual(data.meadow,Array.from({length:6},(_,i)=>'tuft_'+i));
for(const name of data.meadow)reference.add(name);
const flora=read('runtime/flora.bin');
assert.equal(flora.toString('ascii',0,4),'P35F');
assert.equal(flora.readUInt32LE(4),1);
const blocks=flora.readUInt32LE(8);
assert(blocks>0 && flora.length===12+blocks*(4+256*6));
for(const flag of ['ground','meadow']){
  const rows=materials.filter(m=>m[flag]);
  assert.equal(rows.length,1,flag);
  assert(rows[0][flag]===true && rows[0].type==='Surface' && !rows[0].roadSurface);
}
assert.equal(materials.filter(m=>m.canopy).length,1);
for(const car of data.vehicles) {
  if(data.vehicles.indexOf(car)>0 && data.vehicles.indexOf(car)<6)reference.add('driver_'+car.type);
  reference.add(car.body);
  car.tuning?.forEach(t=>reference.add(t.body));
  assert.equal(car.wheels.length,4);
  car.wheels.forEach(({model,position:[x,y,z]},i)=>{
    assert((x>0)===(i<2) && (y<0)===(i%2===0) && Math.abs(z-car.radius)<4,car.name+' '+i);
    reference.add(model);
  });
}
checkCatalog(data,materials,stats,reference);
for(const m of materials) {
  assert(['Surface','Glass','Cutout','Paint','RimFace','RimLip','Carbon'].includes(m.type));
  if(m.canopy)assert(m.canopy===true && m.type==='Cutout' && m.base && !m.normal && !m.roadSurface);
  if(m.meadow)assert(!m.ground && !m.base && !m.normal);
  const maps=['base','normal'];
  if(m.ground)maps.push('yardBase','yardNormal','mudBase','mudNormal');
  for(const field of maps){
    const file=m[field];
    assert.equal(typeof file,'string',field);
    if(!file && !m.ground)continue;
    assert.match(file,/normal$/i.test(field)?/^n_\w+$/:/^t_\w+$/);
    assert.equal(read('textures/'+file+'.png').readUInt32BE(0),0x89504e47);
  }
}
const terrain=new Map(),tileOrigin=new Map();
let plants=0, lamps=0;
for(const t of data.tiles) {
  for(const key of [t.mesh,t.deco])if(key)tileOrigin.set(key,t.center);
  if(t.mesh){reference.add(t.mesh);terrain.set(t.mesh,t.center);}
  if(t.deco)reference.add(t.deco);
  for(const p of t.foliage) {
    assert(p.instances.length && p.instances.every(a=>a.length===5 && a.every(Number.isFinite)&&a[4]>0));
    reference.add(p.mesh);
    plants+=p.instances.length;
  }
  lamps+=t.lights.length;
}
assert.deepEqual([...reference].sort(),Object.keys(stats).sort());
assert.deepEqual(fs.readdirSync(path.join(root,'meshes')).sort(),Object.keys(stats).map(k=>k+'.p35').sort());
const probes=data.starts.flatMap(s=>data.vehicles[0].wheels.map(({position:[a,b]})=>{
  const [x,y,z]=s.position,ang=s.yaw*Math.PI/180,cs=Math.cos(ang),sn=Math.sin(ang);
  return {start:s.name,x:x+cs*a-sn*b,y:y+sn*a+cs*b,z,ground:-Infinity};
}));
let count=0,vertices=0,groundSections=0;
for(const [key,stat] of Object.entries(stats)) {
  const file=read('meshes/'+key+'.p35');
  assert.equal(file.toString('ascii',0,4),'P35M');
  assert.equal(file.readUInt32LE(4),1);
  const n=file.readUInt32LE(8);
  assert.equal(n,stat.sections);
  const origin=terrain.get(key);
  const checks=origin?probes.filter(p=>Math.max(Math.abs(p.x-origin[0]),Math.abs(p.y-origin[1]))<39000):[];
  let off=12,nv=0,nt=0;
  for(let i=0;i<n;i++) {
    const id=file.readUInt32LE(off),v=file.readUInt32LE(off+4),f=file.readUInt32LE(off+8);
    assert(id<materials.length && v>2 && f>2 && f%3===0,key);
    const mat=materials[id],tile=tileOrigin.get(key);
    assert.equal(!!mat.meadow,/^tuft_[0-4]$/.test(key),key+' meadow');
    if(mat.ground){assert(tile,key+' ground');groundSections++;}
    nv+=v;nt+=f/3;
    const start=off+12,idx=start+36*v;
    off=idx+4*f;
    for(let p=start;p<idx;p+=36){
      if(mat.ground){
        // Terrain UV0 is projected in Three.js world metres, V inverted for UE.
        const x=(file.readFloatLE(p)+tile[0])*.0042,y=(file.readFloatLE(p+4)+tile[1])*.0042;
        assert(Math.abs(file.readFloatLE(p+24)+y)<.0002 && Math.abs(file.readFloatLE(p+28)+x-1)<.0002,key+' ground UV');
      }
      if(mat.meadow){
        assert(Math.abs(file.readFloatLE(p+24)+file.readFloatLE(p+4)*.01)<1e-5,key+' meadow X');
        assert(Math.abs(file.readFloatLE(p+28)-Math.max(0,file.readFloatLE(p+8)*.01))<1e-5,key+' meadow height');
      }
      const n2=file.readFloatLE(p+12)**2+file.readFloatLE(p+16)**2+file.readFloatLE(p+20)**2;
      assert(Math.abs(n2-1)<.001,key+' normal');
      assert(Number.isFinite(file.readFloatLE(p)+file.readFloatLE(p+4)+file.readFloatLE(p+8)+file.readFloatLE(p+24)+file.readFloatLE(p+28)));
    }
    for(let p=idx;p<off;p+=12) {
      const a=file.readUInt32LE(p),b=file.readUInt32LE(p+4),c=file.readUInt32LE(p+8);
      assert(a<v && b<v && c<v && a!==b && b!==c && a!==c,key);
      if(!checks.length)continue;
      const A=start+36*a,B=start+36*b,C=start+36*c;
      const x=file.readFloatLE(A),y=file.readFloatLE(A+4);
      const bx=file.readFloatLE(B)-x,by=file.readFloatLE(B+4)-y;
      const cx=file.readFloatLE(C)-x,cy=file.readFloatLE(C+4)-y;
      const det=bx*cy-by*cx;
      if(det>=-1e-4)continue;
      for(const probe of checks){
        const X=probe.x-origin[0]-x,Y=probe.y-origin[1]-y;
        const u=(X*cy-Y*cx)/det,w=(Y*bx-X*by)/det;
        if(u<0||w<0||u+w>1)continue;
        const z=file.readFloatLE(A+8)*(1-u-w)+file.readFloatLE(B+8)*u+file.readFloatLE(C+8)*w;
        if(z<probe.z+45)probe.ground=Math.max(probe.ground,z);
      }
    }
  }
  assert.equal(off,file.length);
  assert.equal(nv,stat.vertices);assert.equal(nt,stat.triangles);
  count+=nt;vertices+=nv;
}
assert(groundSections>0);
for(const p of probes)assert(Math.abs(p.z-p.ground)<20,JSON.stringify(p));
console.log({meshes:reference.size,vertices,triangles:count,materials:materials.length,tiles:data.tiles.length,lamps,plants,blocks,groundSections,
 roads:data.roads.length,poi:data.poi.length,wheelTests:probes.length,maxGapCm:Math.max(...probes.map(p=>Math.abs(p.z-p.ground)))});
