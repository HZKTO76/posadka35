// Профили для PosadkaFit.h из уже записанных P35M. Оси UE и сантиметры.
// node tools/unreal/stance.mjs [каталог PosadkaData] не требует повторной сборки города.
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { tyreProfile } from '../../js/tyresupport.js';

const along=641, across=224, high=621, axis=78, sill=17.5; // шаг каждой оси 1 мм

function geometry(dir,name) {
  if(!/^[a-z0-9_]+$/i.test(name)) throw Error('Нет модели '+name);
  const buf=fs.readFileSync(path.join(dir,'meshes',name+'.p35'));
  if(buf.toString('ascii',0,4)!=='P35M' || buf.readUInt32LE(4)!==1) throw Error('Неверная сетка '+name);
  let offset=12;
  const sections=[];
  for(let n=buf.readUInt32LE(8);n>0;n--) {
    const nv=buf.readUInt32LE(offset+4), nf=buf.readUInt32LE(offset+8);
    offset+=12;
    const v=new Float32Array(buf.buffer,buf.byteOffset+offset,nv*9);
    offset+=nv*36;
    const f=new Uint32Array(buf.buffer,buf.byteOffset+offset,nf);
    offset+=nf*4;
    sections.push({v,f});
  }
  if(offset!==buf.length) throw Error('Размер сетки '+name);
  return sections;
}

// Нижняя выпуклая цепь сохраняет точную нижнюю опору при любом продольном наклоне.
function bottom(sections) {
  const low=new Map(), out=[];
  for(const {v} of sections) for(let i=0;i<v.length;i+=9)
    if(v[i+2]<(low.get(v[i])??Infinity)) low.set(v[i],v[i+2]);
  for(const [x,z] of [...low].sort((a,b)=>a[0]-b[0])) {
    while(out.length>=2) {
      const [a,b]=out.at(-2),[c,d]=out.at(-1);
      if((d-b)*(x-c)<(z-d)*(c-a)) break;
      out.pop();
    }
    out.push([x,z]);
  }
  return out;
}

function rotation(sections,side) {
  const points=[];
  for(const {v} of sections) for(let i=0;i<v.length;i+=9) points.push(side*v[i+1],v[i],v[i+2]);
  const position={count:points.length/3,getX:i=>points[3*i],getY:i=>points[3*i+1],getZ:i=>points[3*i+2]};
  return tyreProfile({attributes:{position}},0,true).map(p=>[p.x,p.r]);
}

// Растеризуем видимый наружный лист, как archfit.js. Координата X в плоскости XZ
// отсчитана от оси ступицы. При наложении расширитель скрывает старую арку.
function raster(skin,sections,center) {
  for(const {v,f} of sections) for(let i=0;i<f.length;i+=3) {
    const a=f[i]*9,b=f[i+1]*9,c=f[i+2]*9;
    const ya=v[a+1],yb=v[b+1],yc=v[c+1];
    if(Math.max(ya,yb,yc)<80.5) continue;
    const xa=(v[a]-center)*10+320,xb=(v[b]-center)*10+320,xc=(v[c]-center)*10+320;
    const lo=Math.max(0,Math.ceil(Math.min(xa,xb,xc))),hi=Math.min(along-1,Math.max(xa,xb,xc));
    if(lo>hi) continue;
    const za=(v[a+2]-sill)*10,zb=(v[b+2]-sill)*10,zc=(v[c+2]-sill)*10;
    const first=Math.max(0,Math.ceil(Math.min(za,zb,zc))),last=Math.min(high-1,Math.max(za,zb,zc));
    const dx=xb-xa,dz=zb-za,ex=xc-xa,ez=zc-za,det=dx*ez-dz*ex;
    if(first>last || Math.abs(det)<1e-9) continue;
    for(let x=lo;x<=hi;x++) for(let z=first;z<=last;z++) {
      const u=((x-xa)*ez-(z-za)*ex)/det, w=((z-za)*dx-(x-xa)*dz)/det;
      if(u<0 || w<0 || u+w>1) continue;
      const at=x*high+z;
      skin[at]=Math.max(skin[at],ya+(yb-ya)*u+(yc-ya)*w);
    }
  }
}

// Первая высота, где колесо проткнуло бы лист. Разности двух соседних сечений
// почти постоянны вдоль Y. Храним их приращения и сворачиваем цепочки нулей.
function steps(skin) {
  const out=[], prev=new Int16Array(across), row=new Int16Array(across);
  let zeros=0;
  function flush() { if(zeros) out.push(zeros); zeros=0; }
  for(let x=0;x<along;x++) {
    let first=across;
    row.fill(825);
    for(let z=0;z<high;z++) {
      const y=skin[x*high+z];
      if(y<80.5) continue;
      const stop=Math.floor((y-axis)*10);
      while(first>stop) row[--first]=z;
    }
    let last=0;
    for(let y=0;y<across;y++) {
      const delta=row[y]-prev[y], change=delta-last;
      prev[y]=row[y];
      last=delta;
      if(!change) { if(++zeros===127) flush(); continue; }
      flush();
      if(Math.abs(change)<=63) out.push(change+192);
      else out.push(128,(change+2048)&255,(change+2048)>>8);
    }
  }
  flush();
  return Buffer.from(out);
}

export function writeStance(dir,hero,source=()=>dir) {
  const {custom,wheels}=hero;
  const profiles=new Map(), maps=[];
  const load=name=>geometry(source(name),name);
  profiles.set(custom.base,bottom(load(custom.base)));
  for(const slot of custom.slots) for(const o of slot.options) {
    if(slot.id==='tyre'||slot.id==='rims') {
      for(const row of o.bySize) for(const [i,key] of row.entries())
        if(!profiles.has(key)) profiles.set(key,rotation(load(key),i%2?1:-1));
    } else for(const {mesh} of [o,...o.fits||[]])
      if(mesh&&!profiles.has(mesh)) profiles.set(mesh,bottom(load(mesh)));
  }
  for(const names of Object.values(custom.motor || {}))
    for(const name of names) profiles.set(name,bottom(load(name)));
  // До 32 см от оси дотягиваются арки, расширители и полка широкого переднего бампера.
  const options=id=>custom.slots.find(s=>s.id===id).options;
  for(const mode of ['front','rear','wide']) {
    const rear=mode==='rear', center=wheels[rear?2:0].position[0];
    const base=new Float32Array(along*high);
    raster(base,load(custom.base),center);
    if(mode==='wide') raster(base,load(options('fbumper')[7].mesh),center);
    for(const {mesh} of options(rear?'rfender':'ffender')) {
      const skin=base.slice();
      if(mesh) raster(skin,load(mesh),center);
      maps.push(steps(skin));
    }
  }
  const header=Buffer.alloc(64);
  header.write('P35F');
  header.writeUInt32LE(1,4);
  header.writeUInt32LE(profiles.size,8);
  header.writeUInt32LE(maps.length,12);
  wheels.forEach((w,i)=>w.position.forEach((p,j)=>header.writeFloatLE(p,16+12*i+4*j)));
  const body=[];
  for(const [name,rows] of profiles) {
    const p=Buffer.alloc(3+name.length+8*rows.length);
    p[0]=name.length;
    p.write(name,1);
    p.writeUInt16LE(rows.length,1+name.length);
    rows.forEach(([x,z],i)=>{
      p.writeFloatLE(x,3+name.length+i*8);
      p.writeFloatLE(z,7+name.length+i*8);
    });
    body.push(p);
  }
  const data=Buffer.concat([header,...body,...maps]);
  fs.mkdirSync(path.join(dir,'runtime'),{recursive:true});
  fs.writeFileSync(path.join(dir,'runtime','stance.bin'),data);
  console.log('Посадка',profiles.size,'профилей,',maps.length,'карт,',data.length,'байт');
}

if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href) {
  const dir=process.argv[2]||'unreal/Content/PosadkaData';
  writeStance(dir,JSON.parse(fs.readFileSync(path.join(dir,'runtime','world.json'))).vehicles[0]);
}
