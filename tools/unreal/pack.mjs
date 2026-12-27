// Статические участки Харовска, отдельные модели, места фонарей и повторяющаяся растительность.
import * as T from 'three';
import fs from 'node:fs';
import path from 'node:path';
import { Mk } from '../../js/yard.js';
import { signalHead } from '../../js/signalhead.js';
import { signalGlass } from '../../js/signalglass.js';
import { writeTraffic } from './traffic.mjs';
import { lowerGroves, writeMeadow } from './meadow.mjs';
import { tufts } from './tufts.mjs';
import { writeDrivers } from './traffic_drivers.mjs';
import city from '../../js/city.js';
import { vehicles } from './vehicles.mjs';
import { prepareCatalog, brands } from './catalog.mjs';
import { writeWraps } from './wraps.mjs';
import { writeStickers } from './stickers.mjs';
import { writeSoft } from './soft.mjs';
import { writePanels } from './panels.mjs';
import { writeInnerFrame } from './inner_frame.mjs';
import { writeStance } from './stance.mjs';
import { Writer, ue } from './mesh.mjs';

const yaw = a => -a*180/Math.PI;
const round = n => Math.round(n*100)/100;
const key = (x,z) => Math.floor(x/260)+','+Math.floor(z/260);
const vehicle = v => ({...v,radius:v.radius*100,wheels:v.wheels.map(w=>({...w,position:ue(w.position)}))});
export async function pack(ctx,dir) {
  const {W,WD}=ctx, writer=new Writer(dir,W);
  const save=(file,data)=>fs.writeFileSync(path.join(dir,file+'.json'),JSON.stringify(data));
  const cars=await vehicles(ctx,writer);
  const {others,garage,vehicleInGarage,yaw:garageYaw,...hero}=cars;
  prepareCatalog(hero.custom);
  await brands(hero.custom,dir);
  hero.custom.menu.push(await writeWraps(dir));
  hero.custom.stickers=await writeStickers(dir);
  writeSoft(dir);
  writeStance(dir,vehicle(hero));
  console.log('Гараж и автомобили',Object.keys(writer.stats).length);
  const chunks=new Map();
  function tile(k) {
    if(!chunks.has(k)) {
      const [i,j]=k.split(',').map(Number);
      chunks.set(k,{center:[i*260+130,0,j*260+130],solid:[],detail:[],foliage:[],lights:[]});
    }
    return chunks.get(k);
  }
  const matrix = new T.Matrix4(), pos = new T.Vector3(), q=new T.Quaternion(), scale = new T.Vector3();
  const prototypes = new Map(), used = new Set();
  function plant(geos,id,ch,instances) {
    if(!instances.length)return;
    if(!prototypes.has(id)) {
      const mesh = writer.mesh('nature_'+prototypes.size,geos,[0,0,0],true);
      prototypes.set(id,mesh);
    }
    const mesh=prototypes.get(id);
    if(!mesh)return;
    const existing=ch.foliage.find(cluster=>cluster.mesh===mesh);
    if(existing)existing.instances.push(...instances);
    else ch.foliage.push({mesh,instances,trunk:/^(birch|spruce)\d+$/.test(id)});
  }
  W.group.updateMatrixWorld(true);
  for(const [k,c] of W.chunks) {
    const ch=tile(k);
    for(const level of ['big','small','near','far'])for(const m of c[level]) {
      used.add(m);
      // Время года согласовано с PosadkaWeather (15 августа).
      // Зимние снежные валы из браузерной сцены оставляем до зимнего режима.
      if(m.material===W.mats.pile)continue;
      // Плоскости глубины луж и контактные тени служат входами шейдеров WebGL.
      if(level==='far'||!m.isMesh||m.material===W.mats.puddle||m.material===W.mats.streetShade)continue;
      if(m.isInstancedMesh) {
        const items=[];
        for(let i=0;i<m.count;i++) {
          m.getMatrixAt(i,matrix);matrix.premultiply(m.matrixWorld).decompose(pos,q,scale);
          items.push([...ue(pos.toArray()),yaw(2*Math.atan2(q.y,q.w)),scale.x].map(round));
        }
        plant([m],m.geometry.uuid+':'+m.material.uuid,ch,items);
      } else (level==='big' && !m.material.transparent ? ch.solid:ch.detail).push(m);
    }
  }
  const groves=lowerGroves(ctx);
  console.log('Посадки на низких участках',groves.reduce((s,t)=>s+t.m.length,0));
  for(const t of [...W.tset,...groves]) {
    const list=W.treeT[t.k][t.v].map(([mat,g])=>new T.Mesh(g,W.mats[mat]));
    plant(list,t.k+t.v,tile(t.ck),t.m.map(([x,y,z,s,a])=>[...ue([x,y,z]),yaw(a),s].map(round)));
  }
  for(const [x,y,z] of W.lamps)tile(key(x,z)).lights.push(ue([x,y,z]).map(round));
  // Рельеф построен отдельной сеткой. Адреса и знаки остаются на собственных опорах.
  W.group.traverse(o=>{
    if(used.has(o)||!o.isMesh||o.isInstancedMesh||!o.geometry?.attributes.position?.count)return;
    const g=o.geometry;
    if(!g.boundingBox)g.computeBoundingBox();
    g.boundingBox.getCenter(pos).applyMatrix4(o.matrixWorld);
    if(!Number.isFinite(pos.x+pos.z))return;
    const c=tile(key(pos.x,pos.z));
    (o.material===W.mats.ground ? c.solid : c.detail).push(o);
  });
  const tiles=[];
  for(const [k,ch] of chunks){
    const index=tiles.length;
    const {solid,detail,center,foliage,lights}=ch;
    const mesh=writer.mesh('city_'+index,solid,center);
    const deco=writer.mesh('detail_'+index,detail,center);
    tiles.push({k,center:ue(center),mesh,deco,foliage,lights});
    if(index%50===0)console.log('Участок',index+1,'/',chunks.size);
  }
  const start = (edge,dist) => {
    const p=WD.at(W.edges[edge],dist);
    const x=p.x-1.85*p.uz,z=p.z+1.85*p.ux;
    return {position:ue([x,WD.surf0(x,z)+.055,z]),yaw:yaw(Math.atan2(p.ux,p.uz)),name:W.edges[edge].name};
  };
  const poi=Object.entries(W.poi).filter(([,p])=>Number.isFinite(p.x+p.z)).map(([id,p])=>{
    const x=p.gx??p.x,z=p.gz??p.z;
    return {id,label:p.name||id,position:ue([x,WD.surf0(x,z),z])};
  });
  const starts=[start(17,11),start(19,38),start(63,22),start(88,50),start(156,200)];
  const roads=city.E.map(([a,b,mid])=>[city.N[a],...mid,city.N[b]].map(([x,z])=>[round(z*100),round(-x*100)]));
  // Светофоры находятся вне W.group. В UE у четырёх стоек общая модель,
  // линзы включаются независимо через Emission, без подмены материала корпуса.
  const post=new Mk();
  signalHead(post);
  writer.model('signal_head',new T.Mesh(post.geo(),
    new T.MeshStandardMaterial({vertexColors:true,roughness:.59,metalness:.24})));
  const glass=signalGlass({})().geometry;
  for(const [name,r,g,b] of [['red',2.4,.037,.016],['yellow',2.5,1.02,.017],['green',.013,1.78,.29]]) {
    const color=new T.Color(r/12,g/12,b/12);
    writer.model('signal_'+name,new T.Mesh(glass,new T.MeshStandardMaterial({color,roughness:.19})));
  }
  await writeDrivers(writer);
  const meadow=tufts(writer);
  const data={version:1,meadow,streetLens:writer.material(W.mats.lamp),roads,credits:'© OpenStreetMap contributors (ODbL)',tiles,starts,poi,
    vehicles:[hero,...others].map(vehicle),garage,garageCar:ue(vehicleInGarage),garageYaw:yaw(garageYaw)};
  fs.mkdirSync(path.join(dir,'runtime'),{recursive:true});
  save('runtime/world',data);save('materials',writer.materials);save('stats',writer.stats);
  writePanels(dir);
  writeInnerFrame(dir);
  save('osm',city);
  await writeTraffic(dir);
  writeMeadow(dir,ctx);
  console.log(tiles.length,'участков,',Object.keys(writer.stats).length,'мешей,',writer.materials.length,
    'материалов,',poi.length,'точек,',tiles.flatMap(t=>t.foliage).reduce((n,f)=>n+f.instances.length,0),'экземпляров');
}
