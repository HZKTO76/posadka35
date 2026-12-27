// Поток Харовска, в метрах UE. Узлы — из той же выгрузки osm.json, что и W.edges.
// Запуск без сборки сцены: node tools/unreal/traffic.mjs [каталог PosadkaData]
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {signalPosts} from '../../js/signalposts.js';

// Последовательные узлы, а не координаты. Все промежуточные точки, ширины и
// принадлежность перекрёсткам читаются из графа. Не соединяем тупики по прямой.
const corridors=[
  // Пустораменская — Советская — Энергетиков
  [235,129,130,131,132,133,116,120,13,134,0,138,18,49,113,114,115,124,125,199,151,40,204,85,104],
  // Каменная — Ленина
  [106,107,108,109,110,49,50,51,52,230],
  // Менжинского — Красноармейская — Архангельская
  [123,20,55,122,65,87,2,16,17,18,138,225,226,227],
  // Молодёжная — Промышленная — Прокатова — Южная — Свободы — Тельмана
  [205,85,6,5,44,43,42,41,40,39,32,31,30,29,28,27,26,25,156,171,159,157,147,176,236],
  // Кольцо через Октябрьскую площадь, Кубенскую, Пушкина и Прокатова
  [155,192,167,27,168,75,28,182,198,199,164,173,162,165,137,113,155]
];
const widths={M:8.4,S:6.6,D:4.8}, speed={M:50/3.6,S:40/3.6,D:25/3.6};
const distance=(a,b)=>Math.hypot(b.x-a.x,b.y-a.y);
const ue=([x,z])=>({x:z,y:-x});

function graph({N,E}) {
  const nodes=N.map(([x,z],i)=>({i,x,z,e:[]}));
  for (const [a,b,mid,t,name,w] of E) {
    const e={a,b,t,name,w:w||widths[t],pts:[N[a],...mid,N[b]]};
    nodes[a].e.push(e);
    nodes[b].e.push(e);
  }
  const streets=['ул. Энергетиков','Южная ул.','ул. Прокатова'];
  const signal=nodes.find(n=>n.e.length===4 && streets.every(s=>n.e.some(e=>s===e.name)));
  if (!signal) throw Error('В выгрузке нет светофора на Энергетиков');
  const posts=signalPosts(signal,()=>true);
  if (posts.length!==4) throw Error('Неполный перекрёсток у светофора');
  signal.e.forEach((e,i)=>{e.post=posts[i];});
  return {nodes,signal};
}

function trace({nodes,signal},chain,loop) {
  const center=[],crossings=[];
  for (let i=1;i<chain.length;i++) {
    const from=chain[i-1],to=chain[i];
    const e=nodes[from].e.find(q=>q.a===to || q.b===to);
    if (!e) throw Error(`Нет дороги ${from}—${to}. Сверьте узлы osm.json`);
    const line=e.a===from ? e.pts : e.pts.toReversed();
    const lane=Math.min(1.85,e.w*.25);
    for (const p of line.slice(0,-1)) center.push({...ue(p),lane,v:speed[e.t]});
    if (nodes[to].e.length>=3) {
      crossings.push({...ue(line.at(-1)),id:to+1,post:nodes[to]===signal ? e.post : null});
    }
  }
  if (!loop) {
    const end=nodes[chain.at(-1)];
    center.push({...center.at(-1),x:end.z,y:-end.x});
  }
  return {center,crossings};
}

function offset(center,loop) {
  const edges=center.slice(0,loop ? center.length : -1).map((p,i)=>{
    const q=center[(i+1)%center.length],d=distance(p,q);
    if (!(d>.01)) throw Error('Нулевая длина звена улицы');
    return {x:(q.x-p.x)/d,y:(q.y-p.y)/d,d,lane:p.lane};
  });
  // Справа от направления (x,y) находится (-y,x). На внутренней стороне
  // поворота оставляем место для дуги, чтобы машина не зашла на тротуар.
  const right=(a,b)=>Math.max(0,Math.atan2(a.x*b.y-a.y*b.x,a.x*b.x+a.y*b.y));
  const at=(p,a,lane)=>({x:p.x-a.y*lane,y:p.y+a.x*lane,v:p.v});
  const result=[];
  for (let i=0;i<center.length;i++) {
    const p=center[i],a=edges[i-1]??(loop ? edges.at(-1) : edges[0]);
    const b=edges[i]??edges.at(-1);
    const angle=right(a,b),dot=a.x*b.x+a.y*b.y;
    if (dot<-.35) throw Error(`Резкий разворот у ${p.x}, ${p.y}`);
    const adjust=.93*Math.max(0,angle-.02)-.36*Math.max(0,right(b,a)-.5);
    const lane=(a.lane+b.lane)*.5-adjust;
    // Смещение в точке пересечения двух касательных. К обычной ширине
    // полосы возвращаемся за 35 м. Соседние отступы не должны пересекаться.
    const before=Math.min(35,.45*a.d),after=Math.min(35,.45*b.d);
    if (adjust && a.d>12) result.push(at({x:p.x-a.x*before,y:p.y-a.y*before,v:p.v},a,a.lane));
    result.push(at(p,{x:a.x+b.x,y:a.y+b.y},lane/(1+dot)));
    if (adjust && b.d>12) result.push(at({x:p.x+b.x*after,y:p.y+b.y*after,v:p.v},b,b.lane));
  }
  return result;
}

function resample(line,loop,step) {
  const pts=loop ? [...line,line[0]] : line, arc=[0];
  for (let i=1;i<pts.length;i++) arc.push(arc.at(-1)+distance(pts[i-1],pts[i]));
  const count=Math.round(arc.at(-1)/step),out=[];
  let j=1;
  for (let i=0;i<count+(loop ? 0 : 1);i++) {
    const s=i*arc.at(-1)/count;
    while (j<arc.length-1 && s>arc[j]) j++;
    const a=pts[j-1],b=pts[j],u=(s-arc[j-1])/(arc[j]-arc[j-1]);
    out.push({x:a.x+(b.x-a.x)*u,y:a.y+(b.y-a.y)*u,v:a.v});
  }
  return out;
}

// Как track() из js/ai.js, работаем по длине пути. За границей продолжаем
// последнюю касательную, у кольца используем соседей по другую сторону шва.
function smooth(line,loop) {
  const a=resample(line,loop,.5);
  const radius=32;
  const weights=Array.from({length:2*radius+1},(_,i)=>Math.exp(-.5*((i-radius)/9)**2));
  const total=weights.reduce((s,x)=>s+x);
  return a.map((p,i)=>{
    let x=0,y=0;
    for (let j=0;j<weights.length;j++) {
      const k=i+j-radius;
      let q=a[(a.length+k)%a.length];
      if (!loop && (k<0 || k>=a.length)) {
        const first=k<0 ? 0 : a.length-1, last=k<0 ? 1 : a.length-2;
        const u=Math.abs(k-first);
        q={x:a[first].x+u*(a[first].x-a[last].x),y:a[first].y+u*(a[first].y-a[last].y)};
      }
      x+=q.x*weights[j];
      y+=q.y*weights[j];
    }
    return {x:x/total,y:y/total,v:p.v};
  });
}

function trajectory(line,loop,chain) {
  const lanes=smooth(line,loop);
  // В северном конце Молодёжной за границей игрового мира стоит стена.
  // Сохраняем 42 метра запаса в обоих направлениях.
  if (chain[0]===205) lanes.splice(0,84);
  if (chain.at(-1)===205) lanes.splice(-84);
  const pts=resample(lanes,loop,1.04);
  const n=pts.length;
  for (let i=0;i<n;i++) {
    const a=pts[(i+n-1)%n],p=pts[i],b=pts[(i+1)%n];
    const cross=(p.x-a.x)*(b.y-p.y)-(p.y-a.y)*(b.x-p.x);
    const k=!loop && (!i || i===n-1) ? 0 : 2*Math.abs(cross)/(distance(a,b)*distance(a,p)*distance(p,b));
    p.bend=k>.009;
    if (k>0) p.v=Math.min(p.v,Math.sqrt(3.4/k));
  }
  // Плавное торможение до входа в поворот и набор скорости на выходе.
  for (const direction of [-1,1]) {
    const accel=direction<0 ? 3.1 : 2.2;
    for (let i=1;i<(loop ? 2*n : n);i++) {
      const j=direction>0 ? i%n : n-1-i%n;
      const p=pts[j],q=pts[(j-direction+n)%n];
      p.v=Math.min(p.v,Math.sqrt(q.v*q.v+2*accel*distance(p,q)));
    }
  }
  const result=[];
  for (let i=0;i<n;) {
    result.push(pts[i]);
    const left=n-i-(loop ? 0 : 1);
    i+=left>=3 && ![0,1,2,3].some(k=>pts[(i+k)%n].bend) ? left===4 ? 2 : 3 : 1;
  }
  return result;
}

function route(map,chain) {
  const loop=chain[0]===chain.at(-1);
  const {center,crossings}=trace(map,chain,loop);
  const points=trajectory(offset(center,loop),loop,chain);
  for (const junction of crossings) {
    let nearest,dist=Infinity;
    for (const p of points) {
      const d=distance(p,junction);
      if (d<dist) { dist=d; nearest=p; }
    }
    if (nearest.id || dist>6) throw Error('Неоднозначный перекрёсток '+junction.id);
    nearest.id=junction.id;
    if (junction.post) {
      const {dx,dz,a}=junction.post;
      nearest.axis=1+a;
      // Точно на перпендикуляре к въезду через центр светофора. Поправку
      // распределяем по соседям, оставляя расстояние до стоп-линии 14,5 м.
      const shift=(junction.x-nearest.x)*dz-(junction.y-nearest.y)*dx;
      const index=points.indexOf(nearest);
      for (let j=-5;j<=5;j++) {
        const p=points[index+j],t=shift*(1-Math.abs(j)/6);
        p.x+=t*dz;
        p.y-=t*dx;
      }
    }
  }
  return {points,loop};
}

export function writeTraffic(dir) {
  const map=graph(JSON.parse(fs.readFileSync(path.join(dir,'osm.json'),'utf8')));
  const routes=corridors.flatMap(chain=>[route(map,chain),route(map,chain.toReversed())]);
  const count=routes.reduce((n,r)=>n+r.points.length,0);
  const bytes=Buffer.alloc(12+routes.length*8+count*20);
  bytes.write('P35T');
  bytes.writeUInt32LE(1,4);
  let i=bytes.writeUInt32LE(routes.length,8);
  for (const {loop,points} of routes) {
    i=bytes.writeUInt32LE(points.length,i);
    i=bytes.writeUInt32LE(+loop,i);
    for (const p of points) {
      i=bytes.writeFloatLE(p.x,i);
      i=bytes.writeFloatLE(p.y,i);
      i=bytes.writeFloatLE(p.v,i);
      i=bytes.writeInt32LE(p.id??0,i);
      i=bytes.writeInt32LE(p.axis??0,i);
    }
  }
  fs.mkdirSync(path.join(dir,'runtime'),{recursive:true});
  fs.writeFileSync(path.join(dir,'runtime','traffic.bin'),bytes);
  console.log('Трафик',routes.length,'маршрутов,',count,'точек,',bytes.length,'байт');
}

if (process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href)
  writeTraffic(process.argv[2]||'unreal/Content/PosadkaData');
