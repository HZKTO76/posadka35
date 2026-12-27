// Автономная мастерская ПК. Вход — траектории и экранные метки из C++.
// node tools/unreal/tuning_view.mjs camera.json output.html [./style ./ink | --budget=15000]
import {execFileSync} from 'node:child_process';
import fs from 'node:fs';
import {paints,coatings,hex,hsv} from '../../js/painteditor.js';
import {bindEnamel,BodyMix,enamelParameters,pearlStrength,paintCost,rimParameters} from './enamel.mjs';
import {ShowroomShop,bindCheckout} from './shop.mjs';
import {loadType} from './lettering.mjs';
import {lacquerRelief} from './drive_damage.mjs';
import {carbonWeave} from '../../js/twill.js';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {fileURLToPath} from 'node:url';
import {loadImage,createCanvas} from '@napi-rs/canvas';

const here=path.dirname(fileURLToPath(import.meta.url)),root=path.resolve(here,'../..');
const data=path.join(root,'unreal/Content/PosadkaData');
const [trace,out]=process.argv.slice(2);
if(!trace || !out?.endsWith('.html')) throw Error('Укажите camera.json и выходной .html');
const load=file=>fs.readFileSync(path.join(data,file));
const zip=b=>gzipSync(b,{level:6}).toString('base64');
const three=file=>fs.readFileSync(path.join(root,'node_modules/three',file));
const camera=JSON.parse(fs.readFileSync(trace,'utf8'));
const {vehicles:[car],garage}=JSON.parse(load('runtime/world.json'));
const {slots,track,hubOffsets,steering,base,motor}=car.custom, {wheels}=car;
const colors=car.custom.menu.find(m=>m.id==='color').options.map(({color,name})=>({color,name}));
const finishes=car.custom.menu.find(m=>m.id==='finish').options.map(({name,finish,description})=>({name,finish,description}));
if(finishes[0]?.finish!==null || finishes.slice(1).some(({finish})=>
  !Array.isArray(finish)||finish.length!==5||!finish.every(v=>Number.isFinite(v)&&v>=0&&v<=1)))
  throw Error('Неверные параметры покрытия');
const kit=car.custom.menu.find(m=>m.id==='kit');
if(!camera.fps || camera.nodes?.[0]?.id!=='home')throw Error('Ожидаются кадры PosadkaOrbit');
// Дополнительные аргументы — два переносимых инструмента C++ Tests/Style и Tests/Ink.
// Слои выбирает валидатор настоящего сохранения, все кроме названия города запекает Surface.
function kharovsk(style,ink){
  if(!style&&!ink)return null;
  if(!style||!ink)throw Error('Нужны оба исполняемых файла Style и Ink');
  const example=path.join(data,'../PosadkaExamples/Kharovsk.p35save');
  const lines=execFileSync(process.execPath,[path.join(here,'../test/unreal-style.mjs'),
    path.resolve(style),data,'--layers',example],{encoding:'utf8'}).trim().split(/\r?\n/);
  const index=lines.findIndex(l=>l.endsWith(' '+Buffer.from('ХАРОВСК').toString('hex')));
  if(index<0||lines.length!==9)throw Error('Нужен образец «Харовск» из девяти слоёв');
  const [row]=lines.splice(index,1);
  const [stamp,zone,x,y,width,height,,,color,opacity,,,,face]=row.split(' ').map(Number);
  if(stamp!==-1||zone!==6||opacity!==100||color!==0xffffff)throw Error('Неверный слой названия');
  const title={text:'ХАРОВСК',face,shift:x*220,rise:y*70+80,width:width*100,height:height*100,size:100,color:0};
  const tga=execFileSync(path.resolve(ink),['--render',path.join(data,'runtime/stamps.bin'),'-',
    path.join(data,'runtime/fonts.p35font')],{input:lines.join('\n')+'\n',maxBuffer:17*1024*1024});
  const bytes=tga.subarray(18);
  if(bytes.length!==2048**2*4||tga[17]!==40)throw Error('Неверный атлас наклеек');
  for(let i=0;i<bytes.length;i+=4){const b=bytes[i];bytes[i]=bytes[i+2];bytes[i+2]=b}
  const settings=Object.fromEntries(fs.readFileSync(example,'utf8').split(/\r?\n/).slice(1)
    .filter(line=>/^[a-zA-Z]+ [0-9]+$/.test(line)).map(line=>line.split(' ')).map(([key,v])=>[key,+v]));
  const parts=Object.fromEntries(slots.map(({id,options})=>{
    const value=settings[id]||0;
    if(!options[value])throw Error('Нет детали '+id);
    return [id,value];
  }));
  parts.rimf=parts.rimr=parts.rims;
  const rimColors=Object.fromEntries(car.custom.wheelMenu.filter(s=>s.id!=='rimSize')
    .map(s=>[s.id.toLowerCase(),s.options[settings[s.id]].color]));
  return {title,parts,rimColors,size:settings.rimSize,paint:settings.color,finish:settings.finish,atlas:zip(bytes)};
}
const extra=process.argv.slice(4);
const budget=extra[0]?.startsWith('--budget=')?extra[0].slice(9):null;
if(budget!==null&&(!/^[1-9][0-9]{0,6}$/.test(budget)||extra.length!==1))
  throw Error('Для отдельной мастерской укажите только --budget=1…9999999');
const demo=budget===null?kharovsk(...extra):null;
const used=new Set(camera.nodes.map(n=>['rimf','rimr'].includes(n.id)?'rims':n.id));
for(const [i,node] of camera.nodes.entries()){
  if(i && node.id!=='kit' && !slots.some(s=>s.id===node.id || s.id==='rims' && ['rimf','rimr'].includes(node.id)))throw Error(node.id);
  for(const end of [...camera.nodes.keys(),...i?['in','out']:[]]){
    if(end===i)continue;
    const p=camera.paths[i+'-'+end];
    if(!p?.length || !p.every(f=>f.length===7 && f.every(Number.isFinite)))throw Error('Нет перехода '+i+'-'+end);
  }
  const inspect=camera.paths[i+'-inspect'];
  if(inspect && (inspect.length<2 || !inspect.every(f=>f.length===7 && f.every(Number.isFinite)) ||
    inspect[0].some((v,k)=>Math.abs(v-node.detail[k])>.001)))throw Error('Неверный крупный план '+node.id);
}
const rows=JSON.parse(load('materials.json')),materials={},meshes={},textures={},images=new Set();
const sounds=['tick.0','tick.1','on'].map(id=>load('runtime/fx/'+id+'.pcm').toString('base64'));

// Компактное хранение без прореживания треугольников. Положения с шагом
// 0,1 мм у машины и 0,4 мм у комнаты, нормали и UV отдельными потоками.
function pack(name) {
  if(!name || meshes[name])return;
  const b=load('meshes/'+name+'.p35'),sections=[],parts=[];
  if(b.toString('ascii',0,4)!=='P35M' || b.readUInt32LE(4)!==1)throw Error(name);
  const step=name===garage ? .0004 : .0001;
  let offset=12;
  for(let j=0;j<b.readUInt32LE(8);j++){
    const id=b.readUInt32LE(offset),n=b.readUInt32LE(offset+4),k=b.readUInt32LE(offset+8);
    const row=materials[id]=rows[id];
    for(const tex of [row.base,row.normal])if(tex)images.add(tex);
    offset+=12;
    const pos=Buffer.alloc(6*n),normal=Buffer.alloc(6*n),uv=Buffer.alloc(8*n),color=Buffer.alloc(4*n);
    for(let i=0;i<n;i++,offset+=36){
      for(let a=0;a<3;a++){
        const src=[1,2,0][a]*4+offset,sign=a ? 1:-1;
        pos.writeInt16LE(Math.round(sign*b.readFloatLE(src)*.01/step),6*i+2*a);
        normal.writeInt16LE(Math.round(sign*b.readFloatLE(src+12)*32767),6*i+2*a);
      }
      uv.writeFloatLE(b.readFloatLE(offset+24),8*i);
      uv.writeFloatLE(b.readFloatLE(offset+28),8*i+4);
      color.writeUInt32LE(b.readUInt32LE(offset+32),i*4);
    }
    const size=n>65535?4:2,indices=Buffer.alloc(4*Math.ceil(k*size/4));
    for(let i=0;i<k;i++,offset+=4){
      const index=b.readUInt32LE(offset);
      if(index>=n)throw Error(name+' — индекс вне сетки');
      indices.writeUIntLE(index,i*size,size);
    }
    sections.push([id,n,k]);
    parts.push(pos,normal,uv,color,indices);
  }
  if(offset!==b.length)throw Error(name);
  meshes[name]={step,sections,data:zip(Buffer.concat(parts))};
}
for(const name of [garage,base,steering,motor.air[0],motor.boost[0]])pack(name);
for(const slot of slots){
  if(!used.has(slot.id))slot.options.length=1+(demo?.parts[slot.id]||0);
  for(const option of slot.options){
    if(demo && option.bySize && option===slot.options[demo.parts[slot.id]]){
      option.city=option.bySize[demo.size];
      for(const name of option.city)pack(name);
    }
    delete option.bySize;
    for(const part of [option,...option.fits||[]])
      for(const name of [part.mesh,...part.wheels||[],...part.hubs||[]])pack(name);
  }
}
for(const name of images){
  const png=load('textures/'+name+'.png');
  const opaque=name.startsWith('t_') && !Object.values(materials).some(m=>m.base===name && ['Glass','Cutout'].includes(m.type));
  if(opaque && png.length>450000){
    const image=await loadImage(png),c=createCanvas(image.width,image.height);
    c.getContext('2d').drawImage(image,0,0);
    textures[name]='data:image/jpeg;base64,'+c.toBuffer('image/jpeg',96).toString('base64');
  }else textures[name]='data:image/png;base64,'+png.toString('base64');
}
if(!camera.sides?.['0-s7'])throw Error('Обновите траектории камеры для малярной');
const rimPalette=Object.fromEntries(car.custom.wheelMenu.filter(s=>s.id==='rimLip'||s.id==='rimFace')
  .map(s=>[s.id.toLowerCase(),s.options[0].color]));
const fonts=load('runtime/fonts.p35font');
loadType(fonts.buffer.slice(fonts.byteOffset,fonts.byteOffset+fonts.length));
const ctx={budget:Number(budget),demo,fonts:zip(fonts),fontLicense:load('runtime/Fonts.md').toString(),three:zip(three('build/three.module.min.js')),materials,meshes,textures,sounds,garage,base,steering,
  slots,track,hubOffsets,wheels,motor,colors,finishes,rimPalette,kit,camera:zip(JSON.stringify(camera))};
const json=JSON.stringify(ctx).replaceAll('<','\\u003c');
const html=fs.readFileSync(path.join(here,'tuning_view.html'),'utf8')
  .replace('/* @@ENAMEL@@ */',()=>[
    'const paints='+JSON.stringify(paints)+',coatings='+JSON.stringify(coatings)+';',
    'const hsv='+hsv.toString()+',hex='+hex.toString()+';',
    lacquerRelief.toString(),enamelParameters.toString(),pearlStrength.toString(),paintCost.toString(),rimParameters.toString(),BodyMix.toString(),bindEnamel.toString()
  ].join('\n'))
  .replace('/* @@SHOP@@ */',()=>ShowroomShop.toString()+'\n'+bindCheckout.toString())
  .replace('/* @@TYPE@@ */',()=>loadType.toString())
  .replace('/* @@WEAVE@@ */',()=>carbonWeave.toString())
  .replace('@@LICENSE@@',()=>three('LICENSE').toString()).replace('@@DATA@@',()=>json);
fs.writeFileSync(out,html);
console.log(Object.keys(meshes).length,'моделей,',images.size,'текстур,',Buffer.byteLength(html),'байт');
