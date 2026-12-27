// Автономный повтор движения C++. Упаковываем только окрестности перекрёстка, исходные P35M не меняем.
import fs from 'node:fs';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {fileURLToPath} from 'node:url';
import {loadImage,createCanvas} from '@napi-rs/canvas';
import {driveAssets,playerTemplate} from './drive_assets.mjs';
import {refine} from './refine.mjs';

const root=fileURLToPath(new URL('../../',import.meta.url));
const [trace,audio,out,field,storm]=process.argv.slice(2);
if(!out?.endsWith('.html'))throw Error('traffic_view.mjs ground.json cam0.ogg,cam1.ogg,cam2.ogg output.html [field.json]');
const data=path.join(root,'unreal/Content/PosadkaData');
const read=p=>fs.readFileSync(path.join(data,p));
const zip=b=>gzipSync(b,{level:5}).toString('base64');
const {vehicles,tiles,meadow,streetLens}=JSON.parse(read('runtime/world.json'));
const drive=trace==='--drive'?await driveAssets(audio,data,vehicles,read,zip):null;
if(drive && storm)throw Error('Дождевой повтор загружается отдельно');
const {posts,runs}=drive||JSON.parse(fs.readFileSync(trace));
const {player,frames}=drive?{frames:[]}:runs[5];
if(!frames.every(f=>f.ground?.length===9))throw Error('Используйте unreal-ground.mjs --heights');
const rows=JSON.parse(read('materials.json')), textures=new Map(), assets={}, plants=[];
const local=([x,y,z])=>[-y*.01-975.6,z*.01+4,x*.01-66.9];
const length=(x,y,z)=>Math.hypot(x,z);
if(drive){
  drive.lamps=tiles.flatMap(t=>t.lights).map(local).filter(p=>length(...p)<145);
  drive.streetLens=streetLens;
}
function pack(name,at=null,steering=-1,dense=false,panel=0){
  const key=panel?'panel_'+name+'_'+panel:dense?'drive_'+name:name;
  if(assets[key])return;
  const source=read((dense?'panels/'+name+'_'+panel:'meshes/'+name)+'.p35');
  if(source.toString('ascii',0,4)!=='P35M')throw Error(name);
  const parts=[],sections=[];
  let removed=0;
  const scale=at ? .01 : name.startsWith('nature_') ? .002 : name.startsWith('tuft_') ? .00005 : .0002;
  for(let off=12,j=0;j<source.readUInt32LE(8);++j){
    let raw=source,pos=off+12,nv=raw.readUInt32LE(off+4),ni=raw.readUInt32LE(off+8),idx=pos+nv*36;
    const id=raw.readUInt32LE(off),row=rows[id];
    off=idx+ni*4;
    if(steering>=0 && id===1){
      const end=steering+9360;
      if(end>ni||end>nv||steering%3)throw Error('Границы руля '+name);
      for(let k=steering;k<end;k++){
        const n=raw.readUInt32LE(idx+k*4);
        if(n<steering||n>=end)throw Error('Повреждена секция руля '+name);
      }
      raw=Buffer.concat([raw.subarray(pos,idx+4*steering),raw.subarray(idx+4*end,off)]);
      pos=0;idx=nv*36;ni-=9360;removed+=9360;
    }
    if(dense){
      const [v,f]=refine(raw.subarray(pos,idx),raw.subarray(idx,idx+4*ni));
      pos=0;idx=v.length;nv=v.length/36;ni=f.length/4;
      raw=Buffer.concat([v,f]);
    }
    const p=Array.from({length:nv},(_,i)=>{
      const v=pos+36*i;
      const q=[-raw.readFloatLE(v+4)*.01,raw.readFloatLE(v+8)*.01,raw.readFloatLE(v)*.01];
      return at?q.map((x,k)=>x+at[k]):q;
    });
    const map=new Map(),indices=[];
    for(let i=0;i<ni;i+=3){
      const face=[0,1,2].map(k=>raw.readUInt32LE(idx+4*(i+k)));
      if(at && face.every(v=>length(...p[v])>(row.roadSurface||row.ground?192:150)))continue;
      for(const v of face){
        if(!map.has(v))map.set(v,map.size);
        indices.push(map.get(v));
      }
    }
    if(!indices.length)continue;
    const uv=!!row.base || !!row.meadow;
    if(row.base)textures.set(row.base,row.ground||row.type==='Cutout'||row.type==='Glass');
    if((row.roadSurface||drive) && row.normal)textures.set(row.normal,true);
    if(row.ground)for(const key of ['base','normal','yardBase','yardNormal','mudBase','mudNormal']){
      if(!row[key])throw Error('Не хватает карты грунта '+key);
      textures.set(row[key],true);
    }
    const mask=drive&&row.type==='Paint';
    const stride=(uv?20:12)+(mask?1:0);
    const vertices=Buffer.alloc(map.size*stride);
    for(const [src,i] of map){
      const v=pos+src*36,k=i*stride;
      p[src].forEach((x,a)=>vertices.writeInt16LE(Math.round(x/scale),k+2*a));
      [-raw.readFloatLE(v+16),raw.readFloatLE(v+20),raw.readFloatLE(v+12)]
        .forEach((x,a)=>vertices.writeInt8(Math.round(127*x),k+6+a));
      // В заезде цвет наносится при чтении. Сохраняем линейное затенение
      // панели до умножения на эмаль, особенно для чёрных машин.
      const paint=!mask && row.paintColor && raw[v+35];
      if(mask)vertices[k+stride-1]=raw[v+35]?255:0;
      for(let a=0;a<3;a++)vertices[k+9+a]=Math.round(raw[v+32+a]*(paint?row.paintColor[a]:1));
      if(uv){
        vertices.writeFloatLE(raw.readFloatLE(v+24),k+12);
        const value=raw.readFloatLE(v+28);
        vertices.writeFloatLE(row.meadow?value:1-value,k+16);
      }
    }
    const list=map.size>65535?new Uint32Array(indices):new Uint16Array(indices);
    sections.push([id,map.size,indices.length,stride]);
    parts.push(vertices,Buffer.from(list.buffer));
  }
  if(steering>=0 && removed!==9360)throw Error('Не найден руль '+name);
  if(parts.length)assets[key]={scale,sections,bytes:zip(Buffer.concat(parts))};
}

for(const t of tiles){
  const p=local(t.center);
  if(Math.max(Math.abs(p[0]),Math.abs(p[2]))<=295){
    if(t.mesh)pack(t.mesh,p);
    if(t.deco)pack(t.deco,p);
  }
  for(const {mesh,instances} of t.foliage){
    for(const [x,y,z,yaw,size] of instances){
      const pt=local([x,y,z]);
      if(length(...pt)>195)continue;
      pack(mesh);
      plants.push([mesh,...pt,yaw,size]);
    }
  }
}
let cover=null;
if(field){
  const points=JSON.parse(fs.readFileSync(field,'utf8'));
  if(meadow?.length!==6 || !Array.isArray(points))throw Error('Ожидаются 6 моделей покрова и массив Flora --json');
  for(const key of meadow)pack(key);
  for(const p of points)
    if(!Array.isArray(p) || p.length!==7 || !p.every(Number.isFinite) ||
       p[4]<=0 || p[5]<=0 || !Number.isInteger(p[6]) || !meadow[p[6]])throw Error('Неверная поза Flora --json');
  cover={meadow,points:zip(Buffer.from(JSON.stringify(points)))};
  console.log('Покров',points.length,'пятен, деревья и кусты',plants.length);
}
const cars=vehicles.slice(0,drive?7:6).map(({body,radius,wheels,tuning,name},index)=>{
  if(storm && body==='saray')body=tuning[0].body;
  if(!drive||index>0&&index<6)pack(body,null,drive?drive.layout[index][12]:-1);
  if(drive)for(let p=0;p<15;p++)pack(body,null,-1,true,p);
  for(const {model} of wheels)pack(model);
  if(index>0&&index<6)pack('driver_'+body);
  return {body,radius,wheels,name};
});
if(drive)pack('saray_steering');
for(const k of ['head','red','green','yellow'])pack('signal_'+k);
const images={};
for(const [k,alpha] of textures){
  const bytes=read('textures/'+k+'.png');
  const image=await loadImage(bytes);
  const a=Math.min(1,(drive?1024:512)/Math.max(image.width,image.height));
  const c=createCanvas(Math.max(1,Math.round(a*image.width)),Math.max(1,Math.round(a*image.height)));
  c.getContext('2d').drawImage(image,0,0,c.width,c.height);
  const type=alpha?'png':'jpeg';
  images[k]='data:image/'+type+';base64,'+c.toBuffer('image/'+type,88).toString('base64');
}
const track=zip(Buffer.from(JSON.stringify(frames)));
const three=zip(fs.readFileSync(path.join(root,'node_modules/three/build/three.module.min.js')));
const sound=drive||audio==='-' ? [] : audio.split(',').map(file=>{
  const bytes=fs.readFileSync(file);
  if(bytes.toString('ascii',0,4)!=='OggS')throw Error('Ожидается файл Ogg');
  return bytes.toString('base64');
});
if(sound.length && sound.length!==3)throw Error('Для каждой камеры нужен свой звук');
// Дополнительный погодный повтор использует исходные позиции капель,
// буфер частиц из PosadkaSpray и стереодорожку из PosadkaRainAudio.
let shower=null;
if(storm){
  const input=file=>fs.readFileSync(path.join(storm,file));
  const seeds=input('drops.bin'), spray=input('spray.bin'), rain=input('rain.ogg');
  if(seeds.length!==11264*36 || rain.toString('ascii',0,4)!=='OggS')throw Error('Downpour / RainAudio');
  let offset=0;
  for(let f=0;f<frames.length;f++)offset+=2+12*spray.readUInt16LE(offset);
  if(offset!==spray.length)throw Error('SprayTrace');
  const lamps=tiles.flatMap(t=>t.lights).map(local).filter(p=>length(...p)<95);
  shower={seeds:zip(seeds),spray:zip(spray),lamps,streetLens,rain:rain.toString('base64')};
}
let template=fs.readFileSync(new URL('traffic_view.html',import.meta.url),'utf8');
if(drive)template=playerTemplate(template);
fs.writeFileSync(out,template.replace('@@LICENSE@@',()=>fs.readFileSync(path.join(root,'node_modules/three/LICENSE'),'utf8'))
  .replace('/*@@WEATHER@@*/',()=>storm ? fs.readFileSync(new URL('rain_view.js',import.meta.url),'utf8') : '')
  .replace('@@ASSETS@@',()=>JSON.stringify({three,assets,cars,rows,plants,cover,images,posts,player,track,sound,shower,drive})));
console.log(drive?'Заезд · '+cars.length+' машин,':'Перекрёсток · '+frames.length+' отсчётов,',
  Object.keys(assets).length,'моделей,',fs.statSync(out).size,'байт');
