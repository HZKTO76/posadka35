// node tools/test/unreal-stance.mjs ./fit [каталог PosadkaData]
// Проверяем результат C++ непосредственно по треугольникам кузова. Не используем
// растровую карту просвета или выпуклую оболочку экспортёра в качестве эталона.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {execFileSync} from 'node:child_process';

const [, ,program,dir='unreal/Content/PosadkaData']=process.argv;
const bin=path.join(dir,'runtime/stance.bin');
const bytes=fs.readFileSync(bin);
assert.equal(bytes.toString('ascii',0,4),'P35F');
assert.equal(bytes.readUInt32LE(4),1);
assert.equal(bytes.readUInt32LE(12),18);
const hero=JSON.parse(fs.readFileSync(path.join(dir,'runtime/world.json'))).vehicles[0];
const names=new Set([hero.custom.base,...hero.custom.motor.boost,...hero.custom.motor.air]);
for(const s of hero.custom.slots) for(const o of s.options) {
  for(const v of [o,...o.fits||[]]) if(v.mesh) names.add(v.mesh);
  if(s.id==='tyre'||s.id==='rims') for(const key of o.bySize.flat()) names.add(key);
}
assert.equal(bytes.readUInt32LE(8),names.size);
for(let i=0;i<4;i++) for(let j=0;j<3;j++)
  assert(Math.abs(hero.wheels[i].position[j]-bytes.readFloatLE(16+i*12+j*4))<.0001);
let off=64;
for(let n=bytes.readUInt32LE(8);n>0;n--) {
  const width=bytes[off++];
  const id=bytes.toString('ascii',off,off+width);
  assert(names.delete(id),id);
  off+=width;
  const points=bytes.readUInt16LE(off);
  assert(points>0 && points<=256);
  off+=points*8+2;
}
assert.equal(names.size,0);
assert(program,'Нужен путь к скомпилированному unreal/Tests/Fit.cpp');
const fixture=execFileSync(process.execPath,['tools/test/unreal-style.mjs','--fixture',dir]);
const output=execFileSync(program,[bin,'--cases'],{input:fixture,encoding:'utf8'});
const models=new Map(), parts=new Map();
function read(key) {
  if(models.has(key)) return models.get(key);
  const b=fs.readFileSync(path.join(dir,'meshes',key+'.p35')), sections=[];
  let p=12;
  assert.equal(b.toString('ascii',0,4),'P35M');
  for(let i=b.readUInt32LE(8);i>0;i--) {
    const n=b.readUInt32LE(p+4), k=b.readUInt32LE(p+8);
    p+=12;
    const v=new Float32Array(b.buffer,b.byteOffset+p,n*9); p+=36*n;
    const f=new Uint32Array(b.buffer,b.byteOffset+p,k); p+=4*k;
    sections.push({v,f});
  }
  assert.equal(p,b.length);
  models.set(key,sections);
  return sections;
}

// Разбивка по 2 см только сокращает число кандидатов для точного луча вдоль Y.
function panel(key) {
  if(parts.has(key)) return parts.get(key);
  const grid=new Map(), floor=[];
  for(const {v,f} of read(key)) {
    for(let i=0;i<v.length;i+=9) if(v[i+2]<24) floor.push(v[i],v[i+2]);
    for(let i=0;i<f.length;i+=3) {
      const a=f[i]*9,b=f[i+1]*9,c=f[i+2]*9;
      const y=v[a+1],y1=v[b+1],y2=v[c+1];
      if(Math.max(Math.abs(y),Math.abs(y1),Math.abs(y2))<80.5) continue;
      const z=v[a+2],z1=v[b+2],z2=v[c+2];
      const lo=Math.min(z,z1,z2),hi=Math.max(z,z1,z2);
      if(lo>80 || hi<17.5) continue;
      const x=v[a],x1=v[b],x2=v[c], bx=x1-x,bz=z1-z,cx=x2-x,cz=z2-z;
      const d=bx*cz-cx*bz;
      if(Math.abs(d)<1e-9) continue;
      const tri={x,y,z,bx,bz,cx,cz,d,by:y1-y,cy:y2-y};
      for(let i=Math.floor(Math.min(x,x1,x2)/2);i<=Math.floor(Math.max(x,x1,x2)/2);i++)
        for(let j=Math.floor(lo/2);j<=Math.floor(hi/2);j++) {
          const k=i*128+j;
          if(!grid.has(k)) grid.set(k,[]);
          grid.get(k).push(tri);
        }
    }
  }
  const result={grid,floor};
  parts.set(key,result);
  return result;
}
let runs=0, probes=0, peak=0, ground=Infinity, support=0, where='';
for(const row of output.trimEnd().split('\n')) {
  if(!row.startsWith('case ')) { console.log(row); continue; }
  const [,d,pitch,...fields]=row.split(' '), drop=Number(d);
  const cp=Math.cos(pitch),sp=Math.sin(pitch);
  const body=fields.slice(28).map(panel), grids=body.map(v=>v.grid).filter(g=>g.size);
  for(const {floor} of body) for(let j=0;j<floor.length;j+=2) {
    const z=28.08+floor[j]*sp+(floor[j+1]-28.08)*cp-drop;
    ground=Math.min(ground,z);
  }
  for(let i=0;i<4;i++) {
    const [x0,y0,z0,yaw,tilt]=fields.slice(7*i,7*i+5).map(Number);
    const s=Math.sign(y0),ct=Math.cos(tilt),st=Math.sin(tilt),cy=Math.cos(yaw),sy=Math.sin(yaw);
    for(const key of fields.slice(7*i+5,7*i+7)) {
      let low=Infinity;
      for(const {v} of read(key)) for(let j=0;j<v.length;j+=9) {
        const a=v[j],b=v[j+1],c=v[j+2];
        const side=b*ct-c*st, dz=b*st+c*ct, y=s*(y0+a*sy+side*cy);
        low=Math.min(low,z0+dz);
        if(y<80.5) continue;
        const dx=x0+a*cy-side*sy, up=z0+dz+drop-28.08;
        const x=dx*cp+up*sp, z=28.08+up*cp-dx*sp;
        if(z<17.5 || z>80) continue;
        let skin=0;
        const cell=Math.floor(x/2)*128+Math.floor(z/2);
        for(const grid of grids) {
          const triangles=grid.get(cell);
          if(!triangles) continue;
          for(const t of triangles) {
            const u=((x-t.x)*t.cz-(z-t.z)*t.cx)/t.d, w=((z-t.z)*t.bx-(x-t.x)*t.bz)/t.d;
            if(u>=0 && w>=0 && u+w<=1) skin=Math.max(skin,s*(t.y+t.by*u+t.cy*w));
          }
        }
        probes++;
        if(skin>=80.5 && y-skin>peak) {
          peak=y-skin;
          where=[runs,i,key,x,y,z,skin].join(' ');
        }
      }
      if(key.startsWith('mod_tyre_')) support=Math.max(support,Math.abs(low+.4));
      else assert(low>0,'Обод задел пол '+key);
    }
  }
  runs++;
}
console.log('Проверены позы',runs,'вершины у крыла',probes,'выход за арку, мм',(peak*10).toFixed(2),
            'зазор до пола, мм',(ground*10).toFixed(2),'ошибка обжатия, мм',(support*10).toFixed(3));
assert(runs>=216 && probes>100000);
assert(ground>=.199,'Касание обвесом пола');
assert(support<=.02,'Отрыв шины от опоры');
assert(peak<=.2,'Шина за аркой '+where);
