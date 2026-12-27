// Данные для заезда. Запускаем тот же wasm при упаковке, чтобы сверить геометрию с каталогом.
import fs from 'node:fs';
import path from 'node:path';
import {loadImage,createCanvas} from '@napi-rs/canvas';
import {sampleCity} from './fleet_ground.mjs';
import {driveBridge} from './drive_bridge.mjs';
import {pilot} from './pilot.mjs';
import {createEngine} from './fleet_audio.mjs';
import {crushMaterial,lacquerRelief} from './drive_damage.mjs';
import {drivePainter,readLacquer} from './drive_paint.mjs';
import {packRims,rimLibrary} from './drive_rims.mjs';
import {driveShoes} from './drive_shoes.mjs';

export async function driveAssets(folder,data,vehicles,read,zip){
  const load=file=>fs.readFileSync(path.join(folder,file));
  const wasm=load('drive.wasm'),road=read('runtime/traffic.bin'),motion=load('motion.bin');
  const {height,solid}=sampleCity(data);
  const bodies=vehicles.map(({type},i)=>read('runtime/'+(i?type:'saray')+'.soft'));
  const {layout,posts,choose,wheelPlan}=await driveBridge(wasm,road,height,solid,vehicles,bodies);
  if(!wheelPlan)throw Error('Для осмотра колёс пересоберите drive.wasm с wheelPlan и wheelShot');
  if(motion.length!==852*325*4||!vehicles.every((v,i)=>choose(i)&&layout[i][12]>0))
    throw Error('Не удалось проверить модель водителя или машины');
  for(const [x,y] of posts){
    const ix=Math.round(512+(x-6690)/25),iy=Math.round(512+(y+97560)/25);
    for(let j=-1;j<=1;j++)for(let k=-1;k<=1;k++)
      if(!(j*k))solid[ix+j+(iy+k)*1025]=1;
  }
  const bank=['E850C','E850L','E1500C','E1500L','E2300C','E2300L','E3300C','E3300L','E4500C','E4500L','E6000C','E6000L','road','gear.0','gear.1'];
  const clips=Object.fromEntries(bank.map(k=>[k,zip(read('runtime/fx/'+k+'.pcm'))]));
  const images={};
  for(const key of ['face','body','face_n','face_r','body_n']){
    const bitmap=await loadImage(read('hero/'+key+'.png'));
    const size=Math.min(bitmap.width,key==='face'?768:512);
    const c=createCanvas(size,Math.round(size*bitmap.height/bitmap.width));
    const g=c.getContext('2d');g.imageSmoothingQuality='high';
    g.drawImage(bitmap,0,0,c.width,c.height);
    images[key]=c.toBuffer('image/png').toString('base64');
  }
  const lacquer=readLacquer(fs.readFileSync(new URL('../../unreal/Source/Posadka35/PosadkaLacquer.h',import.meta.url),'utf8'));
  const {custom}=vehicles[0],rims=packRims(custom,read,zip);
  const views=Object.fromEntries([...custom.slots,...custom.wheelMenu].filter(a=>a.axles).map(a=>[a.id,a.axles]));
  rims.slots.rims[0].name='Заводские';
  return {posts,layout,lacquer,rims,views,bodies:bodies.map(zip),wasm:zip(wasm),road:zip(road),height:zip(Buffer.from(height.buffer)),solid:zip(Buffer.from(solid.buffer)),clips,
    driver:{rig:zip(read('runtime/hero.rig')),images,motion:zip(motion.subarray(672*325*4))}};
}

export function playerTemplate(source){
  const file=key=>fs.readFileSync(new URL(key,import.meta.url),'utf8');
  return source.replace('Харовск · Движение','Харовск · Заезд')
    .replace(/<header>[^]*?<\/footer>/,()=>file('drive_hud.html'))
    .replace('<!--@@PAINT@@-->',()=>file('drive_paint.html'))
    .replace('<!--@@SHOES@@-->',()=>file('drive_shoes.html'))
    .replace('/*@@DRIVE@@*/',()=>[pilot,driveBridge,createEngine,lacquerRelief,crushMaterial,drivePainter,rimLibrary,driveShoes].map(fn=>fn.toString()).join('\n')+'\n'+file('drive_view.js'));
}
