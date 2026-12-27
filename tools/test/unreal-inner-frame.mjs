// node tools/test/unreal-inner-frame.mjs [каталог PosadkaData]
// Зазоры в сантиметрах до реальных треугольников капота и бамперов.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';

const root=process.argv[2]||fileURLToPath(new URL('../../unreal/Content/PosadkaData/',import.meta.url));
const read=file=>fs.readFileSync(path.join(root,file));
const {vehicles}=JSON.parse(read('runtime/world.json'));
const materials=JSON.parse(read('materials.json'));
assert.equal(vehicles.length,7);

function section(body,part){
  const data=read('panels/'+body+'_'+part+'.p35');
  assert.equal(data.toString('ascii',0,4),'P35M');
  assert.equal(data.readUInt32LE(4),1);
  const sections=data.readUInt32LE(8);
  if(part===4)assert.equal(sections,1);
  let p=12;
  const vertices=[],indices=[],colors=new Set(),finishes=new Set();
  for(let k=0;k<sections;k++){
    const id=data.readUInt32LE(p),n=data.readUInt32LE(p+4),count=data.readUInt32LE(p+8);
    p+=12;
    assert(n>0&&count>0&&count%3===0);
    const base=vertices.length;
    for(let j=0;j<n;j++,p+=36){
      const [x,y,z,nx,ny,nz,u,v]=Array.from({length:8},(_,i)=>data.readFloatLE(p+4*i));
      assert(Number.isFinite(x+y+z));
      if(part===4){
        assert(Math.abs(Math.hypot(nx,ny,nz)-1)<.002);
        assert(u>=-13&&u<=-12&&v>=-13&&v<=-12);
        assert.equal(data[p+35],255);
        colors.add(data.readUIntLE(p+32,3));
        finishes.add(data.readBigUInt64LE(p+24));
      }
      vertices.push([x,y,z]);
    }
    for(let j=0;j<count;j++,p+=4){
      const index=data.readUInt32LE(p);
      assert(index<n);
      indices.push(base+index);
    }
    if(part===4){
      assert.equal(id,1);
      assert.equal(materials[id].type,'Surface');
      assert(!materials[id].base&&!materials[id].normal);
      assert(colors.size>65&&finishes.size>25,'Потеряны цвета или фактуры двигателя');
      assert(n>20000&&n<65536);
    }
  }
  assert.equal(p,data.length);
  return {vertices,indices};
}

// Проекция треугольников на XY (капот) или YZ (бампер).
function projection(panel,axis,sign){
  const u=(axis+1)%3,v=(axis+2)%3;
  const bins=new Map(),key=x=>Math.floor(x/5);
  for(let i=0;i<panel.indices.length;i+=3){
    const [a,b,c]=panel.indices.slice(i,i+3).map(j=>panel.vertices[j]);
    const x=b[u]-a[u],y=b[v]-a[v],w=c[u]-a[u],h=c[v]-a[v],det=x*h-y*w;
    if(Math.abs(det)<1e-6)continue;
    for(let j=key(Math.min(a[u],b[u],c[u]));j<=key(Math.max(a[u],b[u],c[u]));j++){
      if(!bins.has(j))bins.set(j,[]);
      bins.get(j).push(p=>{
        const dx=p[u]-a[u],dy=p[v]-a[v];
        const s=(dx*h-dy*w)/det,t=(dy*x-dx*y)/det;
        if(s<0||t<0||s+t>1)return -Infinity;
        return sign*(a[axis]+s*(b[axis]-a[axis])+t*(c[axis]-a[axis])-p[axis]);
      });
    }
  }
  return p=>{
    let gap=-Infinity;
    for(const test of bins.get(key(p[u]))||[])gap=Math.max(gap,test(p));
    return gap;
  };
}

for(const {body} of vehicles){
  const hood=section(body,1),model=section(body,4);
  const front=Math.max(...hood.vertices.map(v=>v[0]));
  const rear=Math.min(...hood.vertices.map(v=>v[0]));
  const tests=[projection(hood,2,1),projection(section(body,2),0,1),projection(section(body,3),0,-1)];
  const gap=[Infinity,Infinity,Infinity],seen=[0,0,0];
  function check(p){
    const [x,y,z]=p;
    assert(z>=27&&Math.abs(y)<80&&Math.abs(x)<front+3);
    if(x>0)assert(x>rear);
    const part=x<0?2:x>front-9&&z<51?1:0;
    const d=tests[part](p);
    if(d!==-Infinity){gap[part]=Math.min(gap[part],d);seen[part]++}
  }
  model.vertices.forEach(check);
  for(let i=0;i<model.indices.length;i+=3){
    const [a,b,c]=model.indices.slice(i,i+3).map(j=>model.vertices[j]);
    check(a.map((x,k)=>(x+b[k]+c[k])/3));
  }
  console.log(body,'минимальные зазоры (см)',gap.map(v=>v.toFixed(2)).join(' / '),seen.join('/'));
  assert(seen[0]>30000&&seen[1]>1000&&seen[2]>1000,body);
  assert(gap.every(d=>d>.15),body+' — пересечение с наружной панелью');
}
