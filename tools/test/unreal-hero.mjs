// Проверка хвата без рендера. На входе hero.rig и серия поз Hero.cpp --motion.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

const [, , track, source='unreal/Content/PosadkaData']=process.argv;
const load=file=>fs.readFileSync(path.join(source,file));
const mesh=load('runtime/hero.rig'),keys=fs.readFileSync(track);
assert.equal(keys.length,852*325*4);
assert.equal(mesh.toString('ascii',0,4),'P35H');
assert.equal(mesh.readUInt32LE(4),2);
assert.equal(mesh.readUInt32LE(8),7);
const hands=[[],[]];
let pos=36,tri=0,verts=0;
for(let layer=0;layer<7;layer++){
  const n=mesh.readUInt32LE(pos),i=mesh.readUInt32LE(pos+4),m=mesh.readUInt32LE(pos+8);
  pos+=12;
  const uv=new Set();
  for(let k=0;k<n;k++){
    const at=pos+60*k,b=mesh[at+52];
    if(layer===0&&[7,8,11,12,21,22,23,24].includes(b)){
      const p=[0,4,8].map(d=>mesh.readFloatLE(at+d));
      hands[Number(p[0]<0)].push({p,at});
    }
    if(layer===1){
      const u=mesh.readFloatLE(at+40),v=mesh.readFloatLE(at+44);
      assert(0<u && u<1 && 0<v && v<1);
      if(mesh.readFloatLE(at+4)<1.52)uv.add(u+','+v);
    }
    if(layer===3)assert(b===25 || b===26);
  }
  if(layer===1)assert(uv.size>600,'Вершины шеи должны иметь собственную развёртку');
  pos+=60*n+4*i+28*m;
  tri+=i/3;verts+=n;
}
assert.equal(pos,mesh.length);
const wheel=load('meshes/saray_steering.p35');
const a=Math.cos(.42),b=Math.sin(.42);
function torus(x,y,z){
  // Из метров Three в систему обода, вперёд направлена ось Z.
  const u=a*y-b*z, v=b*y+a*z;
  return Math.hypot(Math.hypot(x,u)-.182,v);
}
let off=12,rim=0;
for(let i=0;i<wheel.readUInt32LE(8);i++){
  const n=wheel.readUInt32LE(off+4),count=wheel.readUInt32LE(off+8);
  for(let j=0;j<n;j++){
    const v=off+12+j*36;
    const d=torus(-.01*wheel.readFloatLE(v+4)-.36,.01*wheel.readFloatLE(v+8)-.895,.01*wheel.readFloatLE(v)-.16);
    if(d<.021)rim++;
  }
  off+=12+n*36+count*4;
}
assert.equal(off,wheel.length);
assert(rim>1000);
const grip=[[],[]];
for(let frame=672;frame<852;frame++){
  const start=(325*frame+1)*4;
  for(const [side,hand] of hands.entries()){
    let min=1,close=0;
    for(const {p:[x,y,z],at} of hand){
      let X=0,Y=0,Z=0;
      for(let j=0;j<4;j++){
        const w=mesh[at+56+j]/255;
        if(!w)continue;
        const k=start+mesh[at+52+j]*48;
        const cell=r=>keys.readFloatLE(r)*x+keys.readFloatLE(r+4)*y+keys.readFloatLE(r+8)*z+keys.readFloatLE(r+12);
        X+=cell(k)*w;Y+=cell(k+16)*w;Z+=cell(k+32)*w;
      }
      const d=torus(X,Y-.65,Z-.40);
      min=Math.min(min,d);
      if(d<.024)close++;
    }
    grip[side].push({min,close});
  }
}
console.log(verts,'вершин,',tri,'треугольников,',rim,'точек обода');
for(const points of grip){
  const far=Math.max(...points.map(v=>v.min)),near=Math.min(...points.map(v=>v.close));
  console.log('180 поз, наибольшее расстояние от ближайшей точки до оси обода', (far*1000).toFixed(2),'мм, минимум точек в зоне хвата',near);
  assert(far<.023 && near>=3,'Рука отрывается от обода');
}
