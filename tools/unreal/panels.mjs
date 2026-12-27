// node tools/unreal/panels.mjs [путь к PosadkaData]
// Делим исходные кузова по швам штамповки и отдельным деталям из js/soft.js.
// До импорта не дробим треугольники. Вершины P35M переносятся побайтно.
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {fileURLToPath} from 'node:url';
import {TYPES} from '../../js/car.js';
import {hull,openings,plan,gapsOf,Mesher} from '../../js/carmodel.js';
import {optics} from '../../js/carfinish.js';
import {refine} from './refine.mjs';
import {addLining} from './panel_lining.mjs';

const root=fileURLToPath(new URL('../../unreal/Content/PosadkaData/',import.meta.url));
const cabin=readFileSync(new URL('../../unreal/Source/Posadka35/PosadkaCabin.h',import.meta.url),'utf8');
const steering=new Map([...cabin.matchAll(/Make\("([a-z]+)",[^\n]*?,(\d+)\)/g)].map(m=>[m[1],Number(m[2])]));
const wheelCount=Number(cabin.match(/SteeringVertices\s*=\s*(\d+)/)[1]);
const near=(a,b)=>Math.abs(a-b)<1e-5;
const u32=(...values)=>{
  const b=Buffer.alloc(4*values.length);
  values.forEach((v,i)=>b.writeUInt32LE(v,i*4));
  return b;
};

function shell(T,point,owners){
  // dk в shellGeo: общая панель капота с крыльями. Один и тот же шов должен
  // идти от стекла до фары, несмотря на сужение кузова в носу.
  const column=18*6,deck=28*column;
  let first=-1;
  for(let i=0;i<owners.length*3;i+=3){
    const p=point(i);
    if(p[0]>-.72 || p[1]<T.nose || p[2]<T.cab[0]-.03 || p[2]>T.cab[0]+.04)continue;
    if(near(p[3],0)&&near(p[4],1)&&near(point(i+1)[4],17/18)&&near(point(i+2)[3],1/28)){
      first=i;break;
    }
  }
  if(first<0)throw Error('Не найдена штамповка капота '+T.name);
  // UV.x боковин хранит номер столбца plan. Не срезаем диагональю арку,
  // сохраняем порог и разделяем крыло по штатному зазору передней двери.
  const H=hull(T),op=openings(T),gaps=gapsOf(T);
  const cuts=[...op.f,...op.r].flatMap(([a,b])=>[a,b]);
  const perimeter=plan(T,H,T.wagon?[...cuts,.44,.52,.735]:cuts,gaps);
  const outside=op.f[0][1];
  for(let i=0;i<first;i+=3){
    const a=point(i),b=point(i+1),c=point(i+2);
    const u=Math.min(a[3],b[3],c[3])*(perimeter.length-1),j=Math.round(u);
    if(Math.abs(u-j)>.0001||!perimeter[j+1])throw Error('Развёртка крыла '+T.name);
    const p=perimeter[j],q=perimeter[j+1];
    if((p.z+q.z)*.5>gaps[0] && Math.min(p.x,q.x)>=outside-1e-6)
      owners[i/3]=a[0]>0?8:9;
  }
  const limit=T.W*.5-.125;
  for(let j=0;j<28;j++){
    const i=first+j*column,a=point(i),b=point(i+2);
    if(!near(a[3],j/28)||!near(b[3],(j+1)/28)||!near(a[4],1))throw Error('Сетка капота '+T.name);
    const x=(a[0]+b[0])*.5;
    owners.fill(Math.abs(x)<limit?1:x>0?8:9,i/3,(i+column)/3);
  }
  // Нижняя кромка бампера сваривается с торцом кузова в одну компоненту.
  // Узнаём внешний пояс band по его профилю после крышки и отбортовок.
  const hem=first+(T.wagon?1:2)*deck;
  let cursor=hem+2*18*(T.wagon?3:2)*6;
  for(let i=hem;i<cursor;i+=3)owners[i/3]=point(i)[0]>0?8:9;
  function band(id,heights){
    const sign=id===2?1:-1;
    const end=T.wb*.5+sign*.06+(T.wagon?.328:.357);
    const start=cursor;
    const matches=p=>p[2]*sign>end-.02&&heights.some(y=>near(p[1],y));
    while(cursor<owners.length*3 && matches(point(cursor)) && matches(point(cursor+1)) && matches(point(cursor+2))){
      owners[cursor/3]=id;
      cursor+=3;
    }
    if(cursor-start<900||!near(point(start)[1],heights[0]))throw Error('Профиль бампера '+T.name+' '+id);
  }
  if(T.wagon){
    band(2,[.50,.492,.47,.40,.375,.365,.34,.245,.235,.19,.178,.175]);
    band(3,[.52,.512,.49,.40,.32,.30,.25,.18,.175]);
  }else if(T.box){
    band(2,[.515,.513,.50,.455,.41,.398,.396]); // сзади только хром из rearTrim
  }else{
    band(2,[.50,.49,.46,.38,.34,.22,.185,.175]);
    band(3,[.55,.54,.50,.36,.24,.18,.175]);
  }
  // За поясами в shellGeo следуют две передние отбортовки. Чёрная
  // внутренняя стенка подкрылка входит в trim и остаётся на шасси.
  const arch=(T.wagon?44*4:26*2)*6;
  for(let i=cursor;i<cursor+2*arch;i+=3){
    const [x,y,z]=point(i);
    if(Math.abs(x)<.68||y>.68||z<.87)throw Error('Арка крыла '+T.name);
    owners[i/3]=x>0?8:9;
  }
}

// Вставки и детали ламп отделяем от глубоких ниш по тем же треугольникам,
// которые исчезают при снятии блоков в генераторе оптики. Сами вершины и
// атрибуты для результата берём только из экспортированной модели.
function headlights(T,point,owners){
  const H=hull(T),op=openings(T);
  function insert(cut){
    const m=new Mesher();
    optics({...T,cut:{headlight:cut,taillight:true}},H,op,true,{trim:m});
    const xyz=Float32Array.from(m.p);
    return m.i.map(i=>[xyz[i*3],xyz[i*3+1],xyz[i*3+2]]);
  }
  const full=insert(false),bare=insert(true);
  const same=(a,b)=>a.every((v,k)=>near(v,b[k]));
  let start=0;
  while(start<bare.length&&same(bare[start],full[start]))start++;
  const stop=start+full.length-bare.length;
  const border=(T.box?(T.wagon?.362:.384):op.f[1][1])*H.taper(H.hl);
  let j=0,side=0;
  while(j<owners.length*3&&!same(full[start],point(j)))j+=3;
  for(let i=start;i<stop;i+=3){
    const a=full[i],b=full[i+1],c=full[i+2];
    const x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2];
    const X=c[0]-a[0],Y=c[1]-a[1],Z=c[2]-a[2];
    if((y*Z-z*Y)**2+(z*X-x*Z)**2+(x*Y-y*X)**2<1e-18)continue;
    if(j>=owners.length*3||!same(a,point(j))||!same(b,point(j+1))||!same(c,point(j+2)))
      throw Error('Шов оптики '+T.name+' '+j);
    // optics пишет сначала ламели и эмблему, затем правый и левый блок.
    // Сплошной блок включает винты и уплотнение у края решётки.
    if(!side&&Math.min(a[0],b[0],c[0])< -border-.01)side=6;
    if(side&&a[0]>0)side=5;
    owners[j/3]=side||7;
    j+=3;
  }
  if(side!==5)throw Error('Фары '+T.name);
}

// Связность по положению с допуском как в soft.panels. Вершины на разных
// сторонах UV-шва остаются раздельными при записи файла.
function components(point,owners){
  const parent=Int32Array.from(owners,(_,i)=>i),vertices=new Map(),bounds=new Map();
  function rootOf(i){
    while(parent[i]!==i)i=parent[i]=parent[parent[i]];
    return i;
  }
  for(let i=0;i<owners.length;i++){
    if(owners[i]<0)continue;
    for(let j=3*i;j<3*i+3;j++){
      const [x,y,z]=point(j);
      const key=[x,y,z].map(v=>Math.round(v*4000)).join(',');
      if(vertices.has(key))parent[rootOf(i)]=rootOf(vertices.get(key));
      else vertices.set(key,i);
    }
  }
  for(let i=0;i<owners.length;i++){
    if(owners[i]<0)continue;
    const k=rootOf(i);
    if(!bounds.has(k))bounds.set(k,[9,9,9,-9,-9,-9]);
    const b=bounds.get(k);
    for(let j=3*i;j<3*i+3;j++){
      const p=point(j);
      for(let a=0;a<3;a++){
        b[a]=Math.min(b[a],p[a]);
        b[3+a]=Math.max(b[3+a],p[a]);
      }
    }
  }
  return {rootOf,bounds};
}

function trim(T,point,owners){
  const {rootOf,bounds}=components(point,owners);
  const hl=T.L/2;
  for(const [k,[x,y,z,X,Y,Z]] of bounds){
    let part=0;
    // Рассеиватели, щётки, верхняя решётка и поддон не относятся к бамперу.
    if(z>T.wb*.5+.32 && Z>hl-.03 && Y<=(T.box?.53:.501) && Y>.20)part=2;
    if(T.wagon && z>T.wb*.5+.32 && Z>hl && Y<.19 && X-x>T.W)part=2; // нижняя губа
    // Оставить глушитель, днище, рамку номера и фальц пятой двери на месте.
    if(Z<-T.wb*.5-.20 && z<-hl+.03 && Y<=(T.wagon?.5:.551) && Y>.20 &&
       !(Y<.31 && X-x<.14 && Math.abs(x+X)>.6) &&
       !(T.wagon && Y<.25 && X-x>1 && Z-z>.4))part=3;
    // Две форсунки омывателя «Сарая» стоят на самом капоте.
    if(T.wagon && z>T.cab[0]+.015 && Z<T.cab[0]+.075 && y>T.belt && Math.max(-x,X)<.36)part=1;
    if(Math.min(Math.abs(x),Math.abs(X))>.72 && z>T.wb*.5+.34 && Z<hl-.15 &&
       y>.63&&Y<.74)part=x>0?8:9; // боковой повторитель
    if(z>gapsOf(T)[0]&&Z-z>.6&&Math.min(Math.abs(x),Math.abs(X))>.72&&y>.69&&Y<.75)
      part=x>0?8:9; // хромированный молдинг переднего крыла
    owners[k]=part;
  }
  for(let i=0;i<owners.length;i++)if(owners[i]>=0)owners[i]=owners[rootOf(i)];
}

function* sections(source){
  if(source.toString('ascii',0,4)!=='P35M'||source.readUInt32LE(4)!==1)throw Error('Ожидался P35M v1');
  let offset=12;
  for(let s=0;s<source.readUInt32LE(8);s++){
    const id=source.readUInt32LE(offset),nv=source.readUInt32LE(offset+4),ni=source.readUInt32LE(offset+8);
    const begin=offset+12,faces=begin+36*nv;
    offset=faces+ni*4;
    if(!nv||!ni||ni%3||offset>source.length)throw Error('Секция '+id);
    yield {id,vertices:source.subarray(begin,faces),indices:source.subarray(faces,offset)};
  }
  if(offset!==source.length)throw Error('Длина P35M');
}

// Сохраняем индексную сетку и все атрибуты, выбрасываем только ненужные вершины.
function subset({id,vertices,indices},owners,part){
  const map=new Int32Array(vertices.length/36).fill(-1);
  const verts=Buffer.alloc(vertices.length),tris=Buffer.alloc(indices.length);
  let n=0,k=0;
  for(let i=0;i<owners.length;i++)if(owners[i]===part){
    for(let j=3*i;j<3*i+3;j++){
      const old=indices.readUInt32LE(4*j);
      if(old>=map.length)throw Error('Индекс секции '+id);
      if(map[old]<0){
        vertices.copy(verts,n*36,old*36,old*36+36);
        map[old]=n++;
      }
      tris.writeUInt32LE(map[old],4*k++);
    }
  }
  return {id,vertices:verts.subarray(0,n*36),indices:tris.subarray(0,k*4)};
}

function mesh(parts){
  const chunks=[Buffer.from('P35M'),u32(1,parts.length)];
  for(const {id,vertices,indices} of parts)
    chunks.push(u32(id,vertices.length/36,indices.length/4),vertices,indices);
  return Buffer.concat(chunks);
}

export function splitFront(source,type,materials){
  const T=TYPES[type],first=steering.get(type);
  if(!T||!first)throw Error(type);
  const files=Array.from({length:10},()=>[]);
  let removed=0;
  for(const section of sections(source)){
    const {id,vertices,indices}=section,ni=indices.length/4;
    const index=i=>indices.readUInt32LE(4*i);
    const point=i=>{
      const p=36*index(i);
      return [-vertices.readFloatLE(p+4)*.01,vertices.readFloatLE(p+8)*.01,vertices.readFloatLE(p)*.01,
          vertices.readFloatLE(p+24),vertices.readFloatLE(p+28)];
    };
    const owners=new Int8Array(ni/3);
    if(materials[id].type==='Paint')shell(T,point,owners);
    if(id===1){
      for(let i=first;i<first+wheelCount;i++){
        if(index(i)<first||index(i)>=first+wheelCount)throw Error('Границы руля '+type);
        removed++;
      }
      owners.fill(-1,first/3,(first+wheelCount)/3);
      trim(T,point,owners);
      headlights(T,point,owners);
    }
    if(id===3||id===5)for(let i=0;i<ni;i+=3){
      const [x,,z]=point(i);
      if(z>0)owners[i/3]=x>0?5:6;
    }
    // Спецоклейка на капоте ДПС, без полос на дверях и световой балки.
    if(T.police&&materials[id].type==='Cutout'&&point(0)[2]>T.cab[0])owners.fill(1);
    // Передняя табличка закреплена на бампере, задняя — на двери багажника.
    if((id===10||id===18)&&(!T.box||T.wagon))
      for(let i=0;i<ni;i+=3)if(point(i)[2]>T.L/2)owners[i/3]=2;
    for(let part=0;part<files.length;part++)
      if(owners.includes(part))files[part].push(subset(section,owners,part));
  }
  // №4 — моторный отсек из inner_frame.mjs, его генерируют независимо.
  if(removed!==wheelCount||files.some((f,i)=>i===4?f.length:!f.length))throw Error('Разделение '+type);
  return files.map(parts=>parts.length?mesh(parts):null);
}

// У сменных деталей «Сарая» отдельные UV, сглаживание, плотность и порядок
// секций. Переносим только принадлежность граней по точным позициям, после
// того же деления рёбер до 13 см, которым Writer уплотнил комплект мастерской.
export function workshopFront(stock,base,hood,head){
  const keys=new Map();
  const visit=(v,k,fn)=>{
    const pos=i=>{
      const p=36*k.readUInt32LE(i);
      return v.toString('latin1',p,p+12);
    };
    for(let i=0;i<k.length;i+=12)fn(pos(i)+pos(i+4)+pos(i+8),i/12);
  };
  for(const part of [1,5,6,7,8,9]){
    for(const {id,vertices,indices} of sections(stock[part])){
      if(!keys.has(id))keys.set(id,new Map());
      const map=keys.get(id);
      visit(...refine(vertices,indices),key=>{
        const entry=map.get(key);
        if(!entry)map.set(key,{part,left:1});
        else if(entry.part===part)entry.left++;
        else throw Error('Общая грань '+part);
      });
    }
  }
  const files=Array.from({length:10},()=>[]);
  const sides={};
  for(const model of [base,hood,head]){
    for(const section of sections(model)){
      const {id,vertices,indices}=section;
      const owners=new Int8Array(indices.length/12),map=keys.get(id);
      if(map)visit(vertices,indices,(key,i)=>{
        const e=map.get(key);
        if(e?.left){owners[i]=e.part;e.left--;}
      });
      for(let part=0;part<files.length;part++)
        if(owners.includes(part))files[part].push(subset(section,owners,part));
      if(model!==base&&owners.includes(0))throw Error('Не распределены треугольники '+id+' '+owners.filter(o=>!o).length);
    }
    // У штатного капота верхний фальц крыла снимается вместе с крылом.
    // У капотов тюнинга такой фальц уже есть, оставляем только боковины.
    if(model===base)for(const i of [8,9])sides[i===8?'sideL':'sideR']=mesh(files[i]);
  }
  for(const [id,map] of keys)for(const {part,left} of map.values())if(left)throw Error('Потеряна грань '+id+' '+part);
  const out={...sides};
  for(const [i,name] of ['base','hood','','','','lampL','lampR','grille','wingL','wingR'].entries()){
    if(!name)continue;
    const merged=new Map();
    for(const section of files[i]){
      const {id,vertices,indices}=section,prev=merged.get(id);
      if(!prev)merged.set(id,section);
      else{
        const k=Buffer.from(indices);
        for(let j=0;j<k.length;j+=4)k.writeUInt32LE(k.readUInt32LE(j)+prev.vertices.length/36,j);
        merged.set(id,{id,vertices:Buffer.concat([prev.vertices,vertices]),indices:Buffer.concat([prev.indices,k])});
      }
    }
    out[name]=mesh([...merged.values()]);
  }
  return out;
}

// Боковые стёкла, обивка и длинные молдинги проходят поперёк нескольких
// проёмов. Пересекаем треугольники плоскостями швов и сохраняем обе половины.
// У совпадающих рёбер разные атрибуты остаются по каждую сторону UV-шва.
function slicer(section){
  const {vertices:v,indices:k}=section,n=v.length/36,extra=[],corners=[],owners=[];
  const data=i=>i<n?v.subarray(i*36,i*36+36):extra[i-n];
  const xyz=i=>{
    const p=data(i);
    return [-p.readFloatLE(4)*.01,p.readFloatLE(8)*.01,p.readFloatLE(0)*.01];
  };
  const edges=new Map();
  function cross(u,w,x,y){
    if(u>w)return cross(w,u,y,x);
    const t=x/(x-y),key=u+':'+w+':'+t;
    if(edges.has(key))return edges.get(key);
    const a=data(u),b=data(w),c=Buffer.alloc(36);
    for(let i=0;i<32;i+=4)c.writeFloatLE((1-t)*a.readFloatLE(i)+t*b.readFloatLE(i),i);
    const l=Math.hypot(c.readFloatLE(12),c.readFloatLE(16),c.readFloatLE(20));
    for(let i=12;i<24;i+=4)c.writeFloatLE(l>1e-6?c.readFloatLE(i)/l:a.readFloatLE(i),i);
    for(let i=32;i<35;i++)c[i]=Math.round((1-t)*a[i]+t*b[i]);
    c[35]=t<.5?a[35]:b[35];
    edges.set(key,n+extra.length);
    extra.push(c);
    return edges.get(key);
  }
  function cut(poly,signed){
    const d=poly.map(i=>signed(xyz(i))).map(f=>Math.abs(f)<1e-6?0:f);
    if(d.every(x=>x>=0))return [poly,[]];
    if(d.every(x=>x<=0))return [[],poly];
    const pos=[],neg=[];
    for(let i=0;i<poly.length;i++){
      const j=(i+1)%poly.length;
      if(d[i]>=0)pos.push(poly[i]);
      if(d[i]<=0)neg.push(poly[i]);
      if(d[i]*d[j]<0){
        const p=cross(poly[i],poly[j],d[i],d[j]);
        pos.push(p);neg.push(p);
      }
    }
    return [pos,neg];
  }
  const index=j=>k.readUInt32LE(4*j);
  const triangle=i=>[index(3*i),index(3*i+1),index(3*i+2)];
  const put=(poly,part)=>{
    for(let i=2;i<poly.length;i++){
      corners.push(poly[0],poly[i-1],poly[i]);
      owners.push(part);
    }
  };
  function finish(files){
    const indices=Buffer.alloc(4*corners.length);
    corners.forEach((c,i)=>indices.writeUInt32LE(c,i*4));
    const combined={id:section.id,vertices:Buffer.concat([v,...extra]),indices};
    for(const owner of new Set(owners))files[owner].push(subset(combined,owners,owner));
  }
  return {cut,put,triangle,xyz,index,finish};
}

const doorNames=['doorFL','doorFR','doorRL','doorRR','boot'];

// Не разрезаем замки, короба и крепёж. Стекло, щитки, дверные карты и
// длинные накладки маркируем целыми компонентами перед рассечением.
function hardware(T,id,point,owners){
  const {rootOf,bounds}=components(point,owners);
  const {w,hl,z0,z2,z3}=hull(T),[front,,rear]=gapsOf(T);
  const yb=T.belt;
  for(const [k,[x,y,z,X,Y,Z]] of bounds){
    const side=x>0||X<0,inner=Math.min(Math.abs(x),Math.abs(X)),outer=Math.max(-x,X);
    const across=x<=0&&X>=0;
    let owner=0;
    if(id===2){
      if(side&&inner>.48)owner=-1;
      if((T.wagon||T.hatch)&&across&&Z<0)owner=5;
    }else{
      if(side&&z<front+.01&&Z>rear-.01){
        const card=near(y,.24)&&near(Y,yb)&&near(z,z3+.06)&&near(Z,z0-.06);
        const window=inner>w-.12&&y>yb-.025&&Y<yb+.025&&Z-z>.22;
        const molding=inner>w-.04&&y>.46&&Y<.75&&Z-z>.28;
        const strap=inner>w-.1&&near(y,.798)&&near(Y,.802);
        const handle=inner>w-.15&&y>.51&&Y<yb-.05&&z>rear-.035&&Z<front&&Z-z<.48;
        const mirror=inner>w-.13&&y>=yb-.004&&Y<yb+.16&&z>z0-.32&&Z<=z0;
        if(card||window||molding||strap||handle||mirror)owner=-1;
      }
      // Рамка номера, шильдик, замок, уплотнение, плафоны и швы.
      const [innerLight]=openings(T).r[0];
      const belowGlass=y>.50&&Y<T.trunk+.04&&Z< -hl+.11;
      const center=outer<innerLight-.017||across;
      const seal=(T.wagon&&Z< -hl+.07&&y<.54&&Y>.85&&outer<.71)||
          (!T.wagon&&z< -hl+.10&&Z<z3+.024&&y>T.trunk-.11&&inner>.48&&outer<w-.08);
      if((belowGlass&&center)||seal)owner=5;
      // У хэтчбека и универсала заднее стекло и всё, что крепится к нему,
      // уходит с пятой дверью. Полка салона и багажные дуги остаются.
      if((T.wagon||T.hatch)&&z<z2+.03&&Z<z2+.16&&y>(T.wagon?yb:T.trunk)-.015){
        const surface=t=>z3+.015+(z2-.012-z3-.015)*(t-(T.wagon?yb+.015:T.trunk+.005))/(T.H-.035-(T.wagon?yb+.015:T.trunk+.005));
        if(outer<w-.085&&Math.abs(z-surface(y))<.086&&Math.abs(Z-surface(Y))<.095)owner=5;
        if(T.wagon&&across&&y>T.H-.045&&z<z2-.12)owner=5;
      }
    }
    owners[k]=owner;
  }
  for(let i=0;i<owners.length;i++)owners[i]=owners[rootOf(i)];
}

// 0 неподвижная часть, 1…4 FL FR RL RR, 5 крышка багажника.
// Применяется и к обычному кузову, и к уже уплотнённой базе мастерской.
function doors(source,T,materials){
  const files=Array.from({length:6},()=>[]);
  const H=hull(T),[front,middle,rear]=gapsOf(T),[inner,,,lampTop]=openings(T).r[0];
  const bottom=T.wagon?.52:T.box?.565:T.hatch?.535:.582;
  const edge=T.wagon?.705:H.w-H.r-.048;
  const lower=T.wagon?.526:inner-.017;
  for(const section of sections(source)){
    const {id,indices}=section,paint=materials[id].type==='Paint';
    if(!paint&&![1,2,10,12,18,24].includes(id)){files[0].push(section);continue;}
    const {cut,put,triangle,xyz,index,finish}=slicer(section);
    const owners=new Int8Array(indices.length/12);
    if(id===1||id===2)hardware(T,id,i=>xyz(index(i)),owners);
    const side=(poly,sign)=>{
      const pane=id===2;
      const t=y=>(y-T.belt)/(T.H-.035-T.belt);
      const [fixed,rest]=cut(poly,([,,z])=>z-front);
      put(fixed,0);
      const [a,b]=cut(rest,([,y,z])=>z-middle-(pane?.01*t(y):0));
      const [c,d]=cut(b,([,y,z])=>z-rear-(pane?(T.wagon?-.02+.07*t(y):.04+.06*t(y)):0));
      put(a,sign>0?1:2);put(c,sign>0?3:4);put(d,0);
    };
    const boot=(poly,width)=>{
      const plane=([x,,z],sign)=>width*H.taper(z)-x*sign;
      const [r,left]=cut(poly,v=>plane(v,1));
      const [lid,right]=cut(r,v=>plane(v,-1));
      put(left,0);put(right,0);put(lid,5);
    };
    for(let i=0;i<owners.length;i++){
      const poly=triangle(i);
      if(!paint&&id!==24&&owners[i]!==-1){
        let part=owners[i];
        if(id===10||id===18||id===12)part=xyz(poly[0])[2]<0?5:0;
        put(poly,part);
        continue;
      }
      const points=poly.map(xyz),x=points[0][0];
      if(!paint){side(poly,x);continue;}
      if(points.every(([a,y,z])=>Math.abs(a)>H.w-.155&&z<=front+.008&&z>=rear-.008&&y>=.205-1e-6&&y<=T.belt+.005)){
        side(poly,x);
      }else if(points.every(([,y,z])=>y>.40&&z<H.z3+.031&&(!T.wagon||y<T.belt+.005))){
        const [upper,body]=cut(poly,([,y])=>y-bottom);
        put(body,0);
        const [top,low]=cut(upper,([,y])=>y-(T.wagon?.94:lampTop+.018));
        boot(top,edge);boot(low,lower);
      }else put(poly,0);
    }
    finish(files);
  }
  if(files.some(m=>m.length===0))throw Error('Проёмы '+T.name);
  return files.map(mesh);
}

export function splitPanels(source,type,materials){
  const out=splitFront(source,type,materials);
  const [base,...parts]=doors(out[0],TYPES[type],materials);
  out[0]=base;
  return out.concat(parts);
}

export function splitWorkshop(stock,base,hood,head,materials){
  const out=workshopFront(stock,base,hood,head);
  const [chassis,...parts]=doors(out.base,TYPES.sarai,materials);
  out.base=chassis;
  parts.forEach((bytes,i)=>out[doorNames[i]]=bytes);
  return out;
}

export function writePanels(dir=root){
  const read=p=>readFileSync(join(dir,p));
  const {vehicles}=JSON.parse(read('runtime/world.json')),materials=JSON.parse(read('materials.json'));
  mkdirSync(join(dir,'panels'),{recursive:true});
  for(const {type,body} of vehicles){
    const parts=splitPanels(read('meshes/'+body+'.p35'),type,materials);
    for(const [i,p] of parts.entries())if(p)writeFileSync(join(dir,'panels',body+'_'+i+'.p35'),p);
    if(body==='saray'){
      const src=name=>read('meshes/'+name+'.p35');
      const workshop=splitWorkshop(parts,src('saray_base'),src('mod_hood_0'),src('mod_headlight_0'),materials);
      for(const [name,p] of Object.entries(workshop))writeFileSync(join(dir,'panels','saray_'+name+'.p35'),p);
    }
    console.log(body,parts.map(p=>p?.length??'–').join(' / '));
  }
  addLining(dir);
}
if(process.argv[1]&&fileURLToPath(import.meta.url)===resolve(process.argv[1]))writePanels(process.argv[2]);
