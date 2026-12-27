// c++ -std=c++20 -O2 unreal/Tests/Rail.cpp -o rail
// node tools/test/unreal-rail.mjs ./rail [rail.json] [каталог PosadkaData]
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';
import {PerspectiveCamera,Vector3} from 'three';

const [exe,out,dir='unreal/Content/PosadkaData']=process.argv.slice(2);
assert(exe,'Укажите исполняемый файл Tests/Rail.cpp');
const style=fileURLToPath(new URL('./unreal-style.mjs',import.meta.url));
const fixture=spawnSync(process.execPath,[style,'--fixture',dir],{encoding:'utf8'});
if(fixture.error)throw fixture.error;
assert.equal(fixture.status,0,fixture.stderr);
const {custom,wheels,radius}=JSON.parse(fs.readFileSync(path.join(dir,'runtime/world.json'))).vehicles[0];
const views=[];
for(const slot of [...custom.menu,...custom.slots])for(const [i,{view:v}] of slot.options.entries()){
  views.push([slot.id,i,v.yaw,v.pitch,v.dist,...v.t,v.duration].join(' '));
}
const proc=spawnSync(exe,[],{input:[views.length,...views,fixture.stdout].join('\n'),
  encoding:'utf8',maxBuffer:16*1024*1024});
if(proc.error)throw proc.error;
assert.equal(proc.status,0,proc.stderr);
const {fps,nodes,paths,tour,variants,sides}=JSON.parse(proc.stdout);
assert.equal(fps,60);
assert.equal(tour.length,24);
assert.deepEqual(tour.at(-1),[31.5,'toggle']);
for(let k=1;k<tour.length;k++)assert(tour[k][0]>tour[k-1][0]);
assert.equal(nodes[0].id,'home');
const anchors=new Map([['home',[0,0,0]]]);
for(const slot of [...custom.menu,...custom.slots]){
  if(slot.options[0].pin)anchors.set(slot.id,slot.options[0].pin);
}
for(const [axle,id] of ['rimf','rimr'].entries()){
  const [x,y,z]=wheels[1+2*axle].position;
  const stock=custom.track.filter(t=>t.axle===axle && Object.values(t.when).every(v=>v===0));
  anchors.set(id,[x,y+6.8+100*stock.reduce((sum,t)=>sum+t.offset,0),z]);
}
assert.deepEqual(nodes.map(n=>n.id).sort(),[...anchors.keys()].sort());
for(const [i,n] of nodes.entries()){
  assert(n.label.trim().length>0);
  assert(n.point.length===3 && n.point.every((x,k)=>Math.abs(x-anchors.get(n.id)[k])<1e-6),n.id);
  assert.equal(n.neighbors.length,4);
  for(const j of n.neighbors)assert(Number.isInteger(j) && j>=0 && j<nodes.length && i!==j);
}
// Из любой детали достижимы остальные. Общий вид доступен отдельным возвратом.
for(const i of nodes.keys()){
  const seen=new Set([i]);
  for(const j of seen)for(const k of nodes[j].neighbors)seen.add(k);
  for(let j=1;j<nodes.length;j++)assert(seen.has(j),nodes[i].id+' → '+nodes[j].id);
}
const zooms=nodes.filter(n=>n.inspect);
assert.equal(zooms.length,16);
assert.equal(Object.keys(paths).length,(nodes.length+2)*(nodes.length-1)+zooms.length);
let frames=0,maxStep=0,maxChange=0;
const near=(a,b)=>a.length===7 && a.every((v,i)=>Math.abs(v-b[i])<1e-6);
const ends={...nodes.map(n=>n.pose)};
for(let i=1;i<=7;i++)ends['s'+i]=sides['0-s'+i].at(-1);
assert.equal(Object.keys(sides).length,14*nodes.length+42);
const local=([x,y,z])=>new Vector3(-y,z,x);
for(const i of [4,5,6,7]){
  const f=ends['s'+i];
  assert(i<6?f[3]>70:f[3]<-70,'Оптический центр на другой оси');
  assert(!near(f,ends['s'+(i%2?i-1:i+1)]),'Центр и обод должны иметь разные ракурсы');
  // Проецируем окружность шины у внешней кромки. Весь профиль должен быть
  // виден между панелью эмали, переключателем зон и нижним рядом команд.
  const hub=nodes.find(n=>n.id===(i<6?'rimf':'rimr')).point;
  for(const aspect of [16/9,21/9]){
    const vfov=360/Math.PI*Math.atan(Math.tan(f[6]*Math.PI/360)/Math.min(aspect,16/9));
    const cam=new PerspectiveCamera(vfov,aspect,1,4000);
    cam.position.copy(local(f));cam.lookAt(local(f.slice(3)));cam.updateMatrixWorld();
    let high=1,low=0;
    for(let k=0;k<64;k++){
      const p=local(hub),angle=Math.PI*k/32;
      p.z+=Math.cos(angle)*radius;p.y+=Math.sin(angle)*radius;
      p.project(cam);
      const x=.5+.5*p.x,y=.5-.5*p.y;
      assert(Math.abs(p.z)<1&&x>.35&&x<.97&&y>.15&&y<.89,'Шину перекрывает интерфейс, зона '+i);
      high=Math.min(high,y);low=Math.max(low,y);
    }
    assert(low-high>.50,'Слишком мелкий план диска, зона '+i);
  }
}
assert(sides['0-s2'].length>=fps*.8 && !near(ends.s2,ends[0]));
assert(ends.s1[1]>400 && ends.s3[1]<-400);
for(const [name,track] of Object.entries(sides)){
  const [a,b]=name.split('-');
  assert(near(track[0],ends[a]) && near(track.at(-1),ends[b]),name);
  const across=/^s[45]-s[67]$|^s[67]-s[45]$/.test(name);
  if(across)assert(track.length>fps*.8 && track.length<=fps*1.3,name);
  for(const [i,f] of track.entries()){
    assert(f.length===7 && f.every(Number.isFinite) && Math.hypot(f[0],f[1])>180,name);
    if(i)assert(Math.hypot(...f.slice(0,3).map((x,j)=>x-track[i-1][j]))<65,name);
    if(across&&i){
      const step=Math.hypot(...f.slice(0,3).map((x,j)=>x-track[i-1][j]));
      const delta=i<2?step:Math.hypot(...f.slice(0,3).map((x,j)=>x-2*track[i-1][j]+track[i-2][j]));
      assert(step<14 && delta<1 && (i!==track.length-1||step<.5),name+' — рывок при смене оси');
    }
  }
}
for (const [name,track] of Object.entries(paths)){
  const [from,to]=name.split('-');
  const inspect=to==='inspect';
  assert(near(track[0],inspect||to==='out'?nodes[from].detail:nodes[from].pose),name);
  assert(near(track.at(-1),inspect?nodes[from].inspect:to==='in'?nodes[from].detail:nodes[to==='out'?from:to].pose),name);
  assert(track.length>1 && track.length<=2*fps+1);
  const nearby=inspect||nodes[from].neighbors.includes(Number(to)) || to==='in' || to==='out';
  for(let i=1;i<track.length;i++){
    if(inspect)assert(Math.abs(track[i][6]-track[i-1][6])<2.8,name+' — скачок оптического увеличения');
    const eye=track[i].slice(0,3);
    const step=Math.hypot(...eye.map((v,k)=>v-track[i-1][k]));
    const change=i===1?step:Math.hypot(...eye.map((v,k)=>v-2*track[i-1][k]+track[i-2][k]));
    assert(step<65 && change<8,name+' — скачок камеры');
    if(nearby){
      assert(step<24 && change<3,name+' — скачок при навигации');
      maxStep=Math.max(maxStep,step);
      maxChange=Math.max(maxChange,change);
    }
  }
  frames+=track.length;
}
// Все пары вариантов проверяются в обе стороны, включая переход
// от контрольного плеча зеркала на двери к кронштейну на крыле.
let variantsChecked=0;
for(const [idx,{id,pose,point}] of nodes.entries()){
  if(id!=='mirror' && id!=='exhaust')continue;
  const {options}=custom.slots.find(s=>s.id===id);
  const checkPath=(key,from,to)=>{
    const seq=variants[key];
    assert(seq?.length>=2 && seq.length<=2*fps+1,key);
    assert(near(seq[0],from) && near(seq.at(-1),to),key);
    for(const [j,row] of seq.entries()){
      assert(row.every(Number.isFinite));
      if(j>0)assert(Math.hypot(...row.slice(0,3).map((v,a)=>v-seq[j-1][a]))<21,key);
    }
    variantsChecked++;
    frames+=seq.length;
  };
  for(const j of options.keys()){
    const prefix=idx+'-'+j+'-',detail=variants[prefix+'in'].at(-1);
    checkPath(prefix+'in',pose,detail);
    checkPath(prefix+'out',detail,pose);
    if(id==='mirror')checkPath(prefix+'inspect',detail,variants[prefix+'inspect'].at(-1));
    const [px,py,pz]=options[j].pin||point;
    const [x,y,z,tx,ty,tz,fov]=variants[prefix+'inspect']?.at(-1)||detail;
    const d=[px-x,py-y,pz-z],axis=[tx-x,ty-y,tz-z];
    const cos=d.reduce((sum,e,k)=>sum+e*axis[k],0)/Math.hypot(...d)/Math.hypot(...axis);
    assert(cos>Math.cos(fov*Math.PI/360),prefix+'деталь за пределами объектива');
    for(const k of options.keys()){
      const end=idx+'-'+k+'-';
      checkPath(prefix+k,detail,variants[end+'in'].at(-1));
      if(id==='mirror')checkPath(prefix+k+'-macro',variants[prefix+'inspect'].at(-1),variants[end+'inspect'].at(-1));
    }
  }
}
assert.equal(variantsChecked,Object.keys(variants).length);
console.log('Отдельные переходы зеркал и выхлопа',variantsChecked);
// Метка в центре кадра не гарантирует, что целиком виден «Сарай».
// Проверяем все вершины штатной машины в планах выбора, включая резину и бамперы.
// Крупные планы открытой карточки намеренно показывают только часть кузова.
function vertices(model,offset=[0,0,0]){
  const bytes=fs.readFileSync(path.join(dir,'meshes',model+'.p35'));
  assert.equal(bytes.toString('ascii',0,4),'P35M');
  const verts=[];
  let p=12;
  for(let i=0;i<bytes.readUInt32LE(8);i++){
    const n=bytes.readUInt32LE(p+4),k=bytes.readUInt32LE(p+8);
    p+=12;
    for(let j=0;j<n;j++,p+=36)for(let axis=0;axis<3;axis++)
      verts.push(offset[axis]+bytes.readFloatLE(p+axis*4));
    p+=k*4;
  }
  assert.equal(p,bytes.length);
  return new Float64Array(verts);
}
const stockMeshes=[vertices(custom.base),...wheels.map(w=>vertices(w.model,w.position))];
for(const {options:[o]} of custom.slots)if(o.mesh)stockMeshes.push(vertices(o.mesh));
for(const {pose:[x,y,z,a,b,c,fov],id} of nodes){
  const u=a-x,v=b-y,w=c-z,flat=Math.hypot(u,v),length=Math.hypot(flat,w);
  const f=640/Math.tan(fov*Math.PI/360);
  let left=Infinity,right=-Infinity,top=Infinity,bottom=-Infinity;
  for(const verts of stockMeshes)for(let j=0;j<verts.length;j+=3){
    const X=verts[j]-x,Y=verts[j+1]-y,Z=verts[j+2]-z;
    const depth=(u*X+v*Y+w*Z)/length;
    assert(depth>0,id);
    const px=640+f*(u*Y-v*X)/(flat*depth);
    const py=360-f*(flat*Z-w*(u*X+v*Y)/flat)/(length*depth);
    left=Math.min(left,px);right=Math.max(right,px);top=Math.min(top,py);bottom=Math.max(bottom,py);
  }
  assert(left>=16 && right<=1264 && top>=20 && bottom<=650,
    id+' — кузов выходит за границу кадра или под кнопки '+[left,right,top,bottom].map(Math.round));
}
if(out)fs.writeFileSync(out,proc.stdout);
console.log('Пролёты мастерской, планов',nodes.length,'переходов',Object.keys(paths).length,'кадров',frames,
  'макс. шаг при навигации',maxStep.toFixed(2),'см, изменение за кадр',maxChange.toFixed(2),'см');
