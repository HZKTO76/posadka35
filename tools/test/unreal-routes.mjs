// node tools/test/unreal-routes.mjs [каталог PosadkaData]
// Проверка уже собранного файла по реальным дорогам и точкам старта игры.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {signalPosts} from '../../js/signalposts.js';

const dir=process.argv[2]||'unreal/Content/PosadkaData';
const read=name=>fs.readFileSync(path.join(dir,name));
const {N,E}=JSON.parse(read('osm.json'));
const {starts}=JSON.parse(read('runtime/world.json'));
const bytes=read('runtime/traffic.bin');
let at=4;
const int=()=>{const n=bytes.readInt32LE(at);at+=4;return n;};
const num=()=>{const n=bytes.readFloatLE(at);at+=4;assert(Number.isFinite(n));return n;};
assert.equal(bytes.toString('ascii',0,4),'P35T');
assert.equal(int(),1);
const count=int();
assert(count>=10 && count%2===0 && count<=100);
const routes=Array.from({length:count},()=>{
  const n=int(),loop=int();
  assert(n>=400 && n<=10000 && (loop===0 || loop===1));
  const points=Array.from({length:n},()=>({x:num(),y:num(),v:num(),id:int(),axis:int()}));
  return {points,loop};
});
assert.equal(at,bytes.length);

const dist=(a,b)=>Math.hypot(b.x-a.x,b.y-a.y);
const ue=([x,z])=>({x:z,y:-x});
const nodes=N.map(([x,z],i)=>({i,x,z,e:[]}));
const roads=[];
for (const [a,b,mid,t,name,w] of E) {
  const e={a,b,pts:[N[a],...mid,N[b]],w:w||{M:8.4,S:6.6,D:4.8}[t],name};
  nodes[a].e.push(e);
  nodes[b].e.push(e);
  const p=e.pts.map(ue);
  for (let i=1;i<p.length;i++) {
    const q=p[i-1],length=dist(q,p[i]);
    roads.push({...q,dx:(p[i].x-q.x)/length,dy:(p[i].y-q.y)/length,length,half:e.w*.5});
  }
}
const signal=nodes.find(n=>n.e.length===4 && ['ул. Энергетиков','Южная ул.','ул. Прокатова']
  .every(name=>n.e.some(e=>e.name===name)));
const posts=signalPosts(signal,()=>true);
const approaches=[];
let sum=0,total=0,maxTurn=0,maxShift=0,loops=0;
const limits=p=>Math.min(Math.abs(p.y-1965),Math.abs(p.y+1575),Math.abs(p.x+1560),Math.abs(p.x-1325));

for (const {points,loop} of routes) {
  if (loop) loops++;
  else assert(limits(points[0])<25 && limits(points.at(-1))<25);
  const junctions=new Set();
  let length=0;
  for (const [i,p] of points.entries()) {
    const a=points[i-1]??(loop ? points.at(-1) : p);
    const b=points[i+1]??(loop ? points[0] : p);
    const first=dist(a,p),second=dist(p,b),span=dist(a,b);
    assert(span>.5 && p.v>=3 && p.v<=14);
    if (a!==p) {
      assert(first>.7 && first<4);
      assert(Math.abs(p.v*p.v-a.v*a.v)<=2*3.2*first);
      length+=first;
    }
    if (a!==p && b!==p) {
      const angle=Math.atan2(Math.abs((p.x-a.x)*(b.y-p.y)-(p.y-a.y)*(b.x-p.x)),
        (p.x-a.x)*(b.x-p.x)+(p.y-a.y)*(b.y-p.y));
      assert(angle<.33 && 2*Math.sin(angle)/span*p.v*p.v<3.5);
      if (angle>.08) assert(first<1.5 && second<1.5);
      maxTurn=Math.max(maxTurn,angle);
    }
    const dx=(b.x-a.x)/span,dy=(b.y-a.y)/span;
    let edge=Infinity,nearest=Infinity,side=0;
    for (const r of roads) {
      const x=p.x-r.x,y=p.y-r.y,t=x*r.dx+y*r.dy,offset=y*r.dx-x*r.dy;
      if (Math.abs(offset)>6 || t< -6 || t>r.length+6) continue;
      const d=Math.hypot(offset,Math.max(0,-t,t-r.length));
      edge=Math.min(edge,d-r.half);
      const dot=r.dx*dx+r.dy*dy;
      if (Math.abs(dot)>.90 && d<nearest) {nearest=d;side=offset*Math.sign(dot);}
    }
    // На самом повороте ближайшей может стать поперечная улица.
    assert(edge<-.7);
    if (nearest<3 && !N.some(([x,z])=>Math.hypot(p.x-z,p.y+x)<14)) assert(side>0);
    assert(p.id>=0 && p.id<=N.length);
    if (p.id) {
      assert(nodes[p.id-1].e.length>=3 && !junctions.has(p.id));
      junctions.add(p.id);
    }
    if (p.id!==signal.i+1) {assert.equal(p.axis,0); continue;}
    const j=posts.findIndex(q=>dx*(-q.dz)+dy*q.dx>.99);
    assert(j>=0);
    approaches.push(j);
    const q=posts[j];
    assert.equal(p.axis,q.a+1);
    const shift=Math.abs((p.x-signal.z)*q.dz+(p.y+signal.x)*(-q.dx));
    maxShift=Math.max(maxShift,shift);
    assert(shift<.0001);
  }
  for (const n of nodes) {
    if (n.e.length<3) continue;
    const origin=ue(N[n.i]);
    let nearest,range=Infinity;
    for (const p of points) {
      const d=dist(origin,p);
      if (d<range) {range=d;nearest=p;}
    }
    if (range<4 || junctions.has(n.i+1)) {
      assert(range<4);
      assert.equal(nearest.id,n.i+1);
    }
  }
  assert(length>2500);
  sum+=length;
  total+=points.length;
}
assert(loops>=2 && loops<count);
assert.deepEqual(approaches.sort(),[0,1,2,3]);
// Встречные направления не должны пересечься в повороте. Проверяем
// расстояние до отрезков, иначе редкие точки на прямых скроют сближение.
for (const [index,route] of routes.entries()) {
  const opposite=routes[index^1];
  assert.equal(route.loop,opposite.loop);
  for (const p of route.points) {
    let prev=opposite.loop ? opposite.points.at(-1) : null;
    let best=Infinity;
    for (const q of opposite.points) {
      const a=prev;
      prev=q;
      if (!a || Math.abs(a.x-p.x)>10 || Math.abs(a.y-p.y)>10) continue;
      const dx=q.x-a.x,dy=q.y-a.y;
      const u=Math.max(0,Math.min(1,((p.x-a.x)*dx+(p.y-a.y)*dy)/(dx*dx+dy*dy)));
      best=Math.min(best,Math.hypot(p.x-a.x-u*dx,p.y-a.y-u*dy));
    }
    assert(best>1.95 && best<4.5);
  }
}
assert.equal(starts.length,5);
for (const {name,position:[x,y],yaw} of starts) {
  const tx=Math.cos(yaw*Math.PI/180),ty=Math.sin(yaw*Math.PI/180);
  for (const direction of [-1,1]) {
    let close=0;
    for (const {points} of routes) {
      if (points.some((p,i)=>{
        if (!i || Math.hypot(p.x-x/100,p.y-y/100)>(direction>0 ? 1.75 : 4.2)) return false;
        const a=points[i-1];
        return direction*((p.x-a.x)*tx+(p.y-a.y)*ty)>.97*dist(a,p);
      })) close++;
    }
    assert.equal(close,1,name+' направление '+direction);
  }
}
console.log(`Харовск: ${count} трасс, ${loops} кольцевых, ${total} точек, ${(sum/1000).toFixed(2)} км, `+
  `5 стартов × 2, 4 подхода, ошибка светофора ≤ ${(maxShift*1000).toFixed(3)} мм, угол ≤ ${(maxTurn*180/Math.PI).toFixed(2)}°`);
