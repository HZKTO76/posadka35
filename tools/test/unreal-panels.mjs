// node tools/test/unreal-panels.mjs [путь к PosadkaData]
// Проверка исходных треугольников, намеченного шва у крыльев, креплений
// оптики, бамперов и номеров. Запуск ничего не записывает.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {TYPES} from '../../js/car.js';
import {gapsOf} from '../../js/carmodel.js';
import {lined} from '../unreal/panel_lining.mjs';
import {splitFront,workshopFront,splitPanels,splitWorkshop} from '../unreal/panels.mjs';

const read=file=>readFileSync(join(process.argv[2]||'unreal/Content/PosadkaData',file));
const {vehicles}=JSON.parse(read('runtime/world.json'));
const rows=JSON.parse(read('materials.json'));
assert.equal(vehicles.length,7);
function inspect(b,compact=true){
  assert.equal(b.toString('ascii',0,4),'P35M');
  assert.equal(b.readUInt32LE(4),1);
  const parts=new Map();
  let at=12;
  for(let s=0;s<b.readUInt32LE(8);s++){
    const id=b.readUInt32LE(at),n=b.readUInt32LE(at+4),k=b.readUInt32LE(at+8);
    assert(rows[id]&&n>=3&&k>=3&&k%3===0&&!parts.has(id));
    const v=at+12,idx=v+36*n;
    at=idx+k*4;
    assert(at<=b.length);
    const vertices=b.subarray(v,idx);
    const faces=Buffer.alloc(36*k);
    const used=new Set();
    for(let i=0;i<k;i++){
      const q=b.readUInt32LE(idx+4*i);
      assert(q<n);
      used.add(q);
      vertices.copy(faces,36*i,36*q,36*q+36);
    }
    if(compact)assert.equal(used.size,n);
    parts.set(id,{faces,vertices,cursor:0});
  }
  assert.equal(at,b.length);
  assert(parts.size);
  return parts;
}
function visit(section,fn){
  const b=section.vertices;
  for(let p=0;p<b.length;p+=36){
    const x=-b.readFloatLE(p+4)*.01,y=b.readFloatLE(p+8)*.01,z=b.readFloatLE(p)*.01;
    fn(x,y,z,b[p+35],b.readFloatLE(p+24));
  }
}
// Исходные поверхности до разреза и новые части должны занимать ту же
// площадь с тем же направлением обхода. Подкладки проверяем при чтении.
function area(section){
  const b=section.faces,out=[0,0,0,0];
  for(let p=0;p<b.length;p+=108){
    const delta=(axis,offset)=>b.readFloatLE(p+offset+axis)-b.readFloatLE(p+axis);
    const x=delta(0,36),y=delta(4,36),z=delta(8,36);
    const X=delta(0,72),Y=delta(4,72),Z=delta(8,72);
    const u=y*Z-z*Y,v=z*X-x*Z,w=x*Y-y*X;
    out[0]+=Math.hypot(u,v,w);out[1]+=u;out[2]+=v;out[3]+=w;
  }
  return out;
}

function validateDoors(T,before,chassis,doors,modular=false){
  const [a,b,c]=gapsOf(T),w=T.W*.5,h=T.belt;
  const paint=[...before.keys()].find(id=>rows[id].type==='Paint');
  const all=[chassis,...doors];
  assert.equal(doors.length,5);
  for(const part of all)
    assert.deepEqual([...part.keys()],[...before.keys()].filter(id=>part.has(id)));
  for(const [id,section] of before){
    const expected=area(section),actual=[0,0,0,0];
    for(const model of all)if(model.has(id)){
      for(const [i,n] of area(model.get(id)).entries())actual[i]+=n;
    }
    for(let i=0;i<4;i++)assert(Math.abs(expected[i]-actual[i])<.02,
      'Потеря площади или изменение обхода '+T.name+' MI_'+id+' '+(expected[i]-actual[i]));
  }
  for(let i=0;i<4;i++){
    const d=doors[i],side=i%2?-1:1,front=i<2,low=front?b:c,high=front?a:b;
    assert(d.has(paint)&&d.has(1)&&d.has(2));
    let bottom=0,top=0,near=0,far=0,handle=0,inside=0,mirror=0;
    visit(d.get(paint),(x,y,z)=>{
      assert(x*side>w-.155&&y>=.20499&&y<=h+.005&&z>=low-1e-5&&z<=high+1e-5);
      if(y<.206)bottom++;
      if(y>h-.02)top++;
      if(z<low+.006)near++;
      if(z>high-.006)far++;
    });
    assert(Math.min(bottom,top,near,far)>3,'Обрыв края двери '+T.name+' '+i);
    visit(d.get(1),(x,y,z)=>{
      assert(x*side>.35&&y>.22&&z>=low-1e-5&&z<=high+1e-5);
      if(x*side>w-.025&&Math.abs(y-h+.115)<.04&&Math.abs(z-low-.13)<.11)handle++;
      if(x*side<w-.045&&Math.abs(y-.655)<.03)inside++;
      if(x*side>w+.07)mirror++;
    });
    assert(handle>40&&inside>40,'Нет наружной ручки или подлокотника '+T.name+' '+i);
    assert.equal(mirror>0,front&&!modular,'Зеркало '+T.name+' '+i);
    let glassTop=0;
    visit(d.get(2),(x,y,z)=>{
      assert(x*side>.48&&y>=h-1e-5&&z>=low-.021&&z<=high+.011);
      if(y>T.H-.05)glassTop++;
    });
    assert(glassTop>=2&&d.get(2).faces.length>14*108);
    if(T.police)visit(d.get(24),(x,_y,z)=>assert(x*side>w&&z>=low-1e-5&&z<=high+1e-5));
  }
  const lid=doors[4],lift=!!(T.wagon||T.hatch),nose=T.L*.5;
  assert(lid.has(paint)&&lid.has(1));
  assert.equal(lid.has(2),lift);
  assert.equal(lid.has(12),!!T.wagon);
  assert(!lid.has(4)&&!lid.has(5)&&!chassis.has(24)&&!chassis.has(12));
  const zMax=lift?T.cab[2]+.15:T.cab[3]+.032;
  for(const section of lid.values())visit(section,(_x,y,z)=>assert(y>.50&&z<=zMax,'В крышку попал салон '+T.name));
  if(!modular){
    const id=T.wagon?10:18;
    visit(lid.get(id),(_x,_y,z)=>assert(z< -nose));
    if(chassis.has(id))visit(chassis.get(id),(_x,_y,z)=>assert(z>nose));
    assert(chassis.get(4).faces.equals(before.get(4).faces));
  }
}

function verifyPanel(path,raw,T,part){
  const expected=lined(T,part,raw);
  assert(expected.equals(read(path)),path+' устарел');
  const source=inspect(raw);
  if(expected!==raw){
    const trim=inspect(expected),section=trim.get(1);
    assert(section&&section.vertices.length>(source.get(1)?.vertices.length||0));
    for(const [id,original] of source){
      const final=trim.get(id);
      assert(original.faces.equals(final.faces.subarray(0,original.faces.length)),path+' — отделка изменила исходные грани');
      if(id!==1)assert.equal(original.faces.length,final.faces.length);
    }
  }
  if(part>=8){
    const slot=[...source.keys()].find(id=>rows[id].type==='Paint');
    assert(slot!==undefined,path+' — нет канала эмали');
    let active=0;
    visit(source.get(slot),(_x,_y,_z,alpha,u)=>{
      assert(alpha===0||alpha===255);
      if(alpha&&u>=-.5)active++;
    });
    assert(active>.6*source.get(slot).vertices.length/36,path+' — недоступна покраска');
  }
  return source;
}

// Отдельно проверяем разбор мастерской. Вершины мастерской уже уплотнены,
// на каждом шве должны сохраниться все их 36 байт, а также порядок обхода.
function workshop(stock){
  const original=['saray_base','mod_hood_0','mod_headlight_0'].map(n=>read('meshes/'+n+'.p35'));
  const out=splitWorkshop(stock,...original,rows),T=TYPES.sarai;
  const actual={},names=['base','hood','','','','lampL','lampR','grille','wingL','wingR',
    'doorFL','doorFR','doorRL','doorRR','boot'];
  for(const [name,expected] of Object.entries(out)){
    const id=name==='sideL'?8:name==='sideR'?9:names.indexOf(name);
    actual[name]=verifyPanel('panels/saray_'+name+'.p35',expected,T,id);
  }
  const {hood,grille,lampL,lampR,wingL,wingR,sideL,sideR}=actual;
  const base=inspect(workshopFront(stock,...original).base);
  validateDoors(T,base,actual.base,names.slice(10).map(k=>actual[k]),true);
  assert.equal(Object.keys(out).length,14);
  // В исходных файлах refine пропускает вырожденные грани, их неиспользуемые вершины остаются.
  const [body,deck,lights]=original.map(b=>inspect(b,false));
  assert.deepEqual([...base.keys()],[...body.keys()]);
  assert.deepEqual([...hood.keys()],[1,0]);
  assert.deepEqual([...grille.keys()],[1]);
  for(const [wing,side,lamp,sign] of [[wingL,sideL,lampL,1],[wingR,sideR,lampR,-1]]){
    assert.deepEqual([...wing.keys()],[1,0]);
    assert.deepEqual([...side.keys()],[1,0]);
    assert.deepEqual([...lamp.keys()],[1,3,5]);
    for(const section of wing.values())visit(section,(x,y,z)=>assert(x*sign>.65&&y<.97&&z>.81));
    for(const section of lamp.values())visit(section,(x,y,z)=>assert(x*sign>.34&&y>.57&&z>1.98));
    assert.equal(lamp.get(3).faces.length*2,lights.get(3).faces.length);
    assert(wing.get(1).faces.equals(side.get(1).faces));
    const deckPart=wing.get(0).faces,wall=side.get(0).faces;
    assert.equal(deckPart.length,wall.length+180*108);
    assert(deckPart.subarray(0,wall.length).equals(wall));
  }
  // Сверяем кратность всех граней, включая форсунки и повторители.
  function partition(target,...pieces){
    const tally=new Map();
    function add(section,direction){
      const b=section.faces;
      for(let i=0;i<b.length;i+=108){
        const key=b.toString('latin1',i,i+108);
        const n=(tally.get(key)??0)+direction;
        if(n===0)tally.delete(key);else tally.set(key,n);
      }
    }
    for(const id of new Set([target,...pieces].flatMap(p=>[...p.keys()]))){
      add(target.get(id),1);
      for(const part of pieces)if(part.has(id))add(part.get(id),-1);
      assert.equal(tally.size,0,'Расхождение треугольников материала '+id);
    }
  }
  partition(lights,grille,lampL,lampR);
  partition(body,base,sideL,sideR,new Map([[1,hood.get(1)]]));
  const strip=(wing,side)=>new Map([[0,{faces:wing.get(0).faces.subarray(side.get(0).faces.length)}]]);
  partition(deck,new Map([[0,hood.get(0)]]),strip(wingL,sideL),strip(wingR,sideR));
  console.log('Мастерская — 14 панелей, проверены площади, маски и атрибуты.');
}
let total=0;
for(const {type,body} of vehicles){
  const T=TYPES[type],half=T.L/2,source=read('meshes/'+body+'.p35');
  const raw=inspect(source),exported=splitPanels(source,type,rows);
  if(body==='saray')workshop(exported);
  const pieces=exported.map((data,i)=>{
    if(i===4)return new Map(); // моторный отсек проверяет unreal-inner-frame.mjs
    const sections=verifyPanel('panels/'+body+'_'+i+'.p35',data,T,i);
    assert.deepEqual([...sections.keys()],[...raw.keys()].filter(k=>sections.has(k)));
    return sections;
  });
  const parts=pieces.slice(0,10);
  parts[0]=inspect(splitFront(source,type,rows)[0]);
  validateDoors(T,parts[0],pieces[0],pieces.slice(10));
  const [car,hood,front,rear,,leftLamp,rightLamp,grille,leftWing,rightWing]=parts;
  // Находим удалённый блок руля независимо от таблицы позиционирования:
  // пропущено ровно 3120 подряд идущих треугольников только в MI_1.
  let removed=0,from=-1;
  for(const [id,{faces}] of raw){
    const out=parts.map(m=>m.get(id)).filter(Boolean);
    for(let p=0;p<faces.length;p+=108){
      const dest=out.find(s=>s.cursor<s.faces.length&&faces.compare(s.faces,s.cursor,s.cursor+108,p,p+108)===0);
      if(dest){
        dest.cursor+=108;
        total++;
      }else{
        assert.equal(id,1);
        if(from<0)from=p;
        assert.equal(p,from+removed*108);
        for(let at=p;at<p+108;at+=36){
          const x=-faces.readFloatLE(at+4)*.01-.36;
          const y=faces.readFloatLE(at+8)*.01-T.belt+.055;
          const z=faces.readFloatLE(at)*.01-T.cab[1]+.10;
          assert(Math.hypot(x,y,z)<.22,'Снят не руль '+type);
        }
        removed++;
      }
    }
    for(const s of out)assert.equal(s.cursor,s.faces.length);
  }
  assert.equal(removed,3120);
  const paint=[...raw.keys()].find(id=>rows[id].type==='Paint');
  const plates=T.wagon?10:18;
  assert(car.has(paint)&&car.has(1)&&car.has(plates));
  for(const id of [2,4])assert(car.get(id).faces.equals(raw.get(id).faces));
  assert(!car.has(3));
  visit(car.get(5),(_x,_y,z)=>assert(z<0));
  assert.deepEqual([...grille.keys()],[1]);
  visit(grille.get(1),(x,y,z)=>assert(Math.abs(x)<.39&&z>half-.095&&y>.5&&y<T.nose));
  for(const [side,lamp,wing] of [[1,leftLamp,leftWing],[-1,rightLamp,rightWing]]){
    assert.deepEqual([...lamp.keys()],[1,3,5]);
    assert.deepEqual([...wing.keys()],[paint,1]);
    for(const s of lamp.values())visit(s,(x,y,z)=>assert(x*side>.22&&z>half-.15&&y>.5&&y<T.nose));
    assert.equal(lamp.get(3).faces.length*2,raw.get(3).faces.length);
    visit(wing.get(paint),(x,y,z)=>assert(x*side>.59&&z>.8&&y<T.belt+.04));
    visit(wing.get(1),(x,y,z)=>assert(x*side>.72&&y>.63&&y<.75&&
      (z>T.wb/2||((T.wagon||T.lamp==='quad')&&z>gapsOf(T)[0]&&y>.70))));
    const c=T.wb*.5+.06;
    let inner=0,wheelArch=0;
    visit(car.get(1),(x,y,z)=>{
      if(Math.abs(x*side-(T.W/2-.4))<1e-5&&Math.abs(z-c)<.38&&y<.65)inner++;
    });
    visit(wing.get(paint),(x,y,z)=>{
      if(Math.abs(Math.hypot(z-c,y-.285)-(T.wagon?.328:.357))<.002)wheelArch++;
    });
    assert(inner>50&&wheelArch>40,'Подкрылок и арка '+body);
  }
  if(T.police){
    assert(hood.get(25).faces.equals(raw.get(25).faces)); // надпись
    for(const id of [24,26])assert(car.get(id).faces.equals(raw.get(id).faces)); // двери и маячки
  }
  assert.equal(front.has(plates),!!(!T.box||T.wagon));
  if(front.has(plates)){
    visit(front.get(plates),(_x,_y,z)=>assert(z>half));
    visit(car.get(plates),(_x,_y,z)=>assert(z< -half));
  }
  assert.equal(hood.get(paint).faces.length,24*18*6*36);
  const seam=new Set();
  let sides=0;
  visit(hood.get(paint),(x,y,z,mask,u)=>{
    assert(Math.abs(x)<T.W*.5-.10&&y>T.nose-.03&&z>=T.cab[0]-.021&&mask===255);
    if(Math.abs(Math.min(u,1-u)-2/28)<1e-6){
      seam.add([x,y,z].join());
      sides|=x<0?1:2;
    }
  });
  assert.equal(sides,3);
  assert.equal(seam.size,38);
  for(const wing of [leftWing,rightWing])visit(wing.get(paint),(x,y,z)=>seam.delete([x,y,z].join()));
  assert.equal(seam.size,0,'Щель в закрытом капоте '+body);
  const counts=[];
  for(const [index,part] of parts.entries()){
    if(index===4)continue;
    let n=0,maxX=-9,minX=9,far=-9;
    const sign=index===3?-1:1;
    for(const [id,section] of part){
      n+=section.faces.length/108;
      if(index!==2&&index!==3)continue;
      assert(id===1||id===paint||id===plates);
      visit(section,(x,y,z)=>{
        maxX=Math.max(maxX,x);minX=Math.min(minX,x);far=Math.max(far,z*sign);
        assert(y>=.163&&y<=.551&&z*sign>T.wb*.5+.2);
        if(index===3&&id===1&&Math.abs(x)>.39&&Math.abs(x)<.51&&y>.20&&y<.28)
          assert(z> -half-.065,'Отделён выхлоп '+body);
      });
    }
    if(index===2||index===3){
      assert(maxX>T.W*.49&&Math.abs(minX+maxX)<.002&&far>half+.04);
      assert(part.get(1).faces.length>=120*108);
    }
    counts.push(n);
  }
  console.log(body,counts.join(' + '),'до разреза, четыре двери и крышка проверены');
}
console.log(vehicles.length,'машин,',total,'исходных треугольников без руля, швы капотов совпадают.');
