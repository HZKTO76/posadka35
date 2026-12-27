// Снимок штатной позы drive для статических пассажирских салонов в UE.
// Система координат и ноль кузова совпадают со stock() в vehicles.mjs.
import {readFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
import {createCanvas,loadImage} from '@napi-rs/canvas';
import * as T from 'three';
import {GCar} from '../../js/phys.js';
import {DET} from '../../js/carmodel.js';
import {Human} from '../../js/human.js';
import {PPL,loadPeople} from '../../js/people.js';
import {driver} from '../../js/anim.js';
import {trafficSeat} from '../../js/trafficseat.js';

const root=new URL('../../',import.meta.url);
const looks={
  klassik:{id:'m1',tint:'#8a5038',hat:'beanie',hatc:'#363d49'},
  klin:{id:'f1',tint:'#7c2f2f',fem:1},
  torp:{id:'m2',tint:'#4a6a94'},
  partner:{id:'f1',tint:'#b0a48c',fem:1},
  granit:{id:'m1',tint:'#4d6a52',hat:'cap',hatc:'#2c2e34'}
};

// pack.mjs уже загрузил эти скелеты. При отдельном запуске читаем те же
// JSON через штатный разборщик без WebGL, исходные WebP читаем ниже.
async function loadRigs(ids) {
  const missing=ids.filter(id=>!PPL.has(id));
  if (!missing.length) return;
  const fetch=globalThis.fetch, load=T.TextureLoader.prototype.load;
  try {
    globalThis.fetch=async file=>new Response(await readFile(new URL(file,root)));
    T.TextureLoader.prototype.load=(_,ready)=>ready(new T.Texture());
    await loadPeople({small_tex:1},missing);
    for (const id of missing) if (!PPL.has(id)) throw Error('Нет модели прохожего '+id);
  } finally {
    globalThis.fetch=fetch;
    T.TextureLoader.prototype.load=load;
  }
}

async function texture(id, normal=false) {
  const src=await loadImage(fileURLToPath(new URL('ppl/'+id+(normal?'n':'c')+'.webp',root)));
  const size=normal?256:512;
  const canvas=createCanvas(size,size), context=canvas.getContext('2d');
  context.imageSmoothingQuality='high';
  context.drawImage(src,0,0,size,size);
  const map=new T.Texture(canvas);
  if (!normal) map.colorSpace=T.SRGBColorSpace;
  return map;
}

// Две точки, пропущенные через одно и то же линейное смешивание костей,
// дают нормаль без переноса суставов. Сохраняем сглаживание на швах UV.
function freeze(mesh, bodyInverse, material, tint) {
  const src=mesh.geometry, a=src.attributes, count=a.position.count;
  const local=new T.Matrix4().multiplyMatrices(bodyInverse,mesh.matrixWorld);
  const geometry=new T.BufferGeometry(), p=new T.Vector3(), n=new T.Vector3();
  const position=new T.BufferAttribute(new Float32Array(count*3),3);
  const normal=new T.BufferAttribute(new Float32Array(count*3),3);
  const color=a.color || new T.BufferAttribute(new Float32Array(count*3).fill(1),3);
  for (let i=0;i<count;i++) {
    p.fromBufferAttribute(a.position,i);
    n.fromBufferAttribute(a.normal,i).add(p);
    mesh.applyBoneTransform(i,p).applyMatrix4(local);
    mesh.applyBoneTransform(i,n).applyMatrix4(local).sub(p).normalize();
    position.setXYZ(i,p.x,p.y,p.z);
    normal.setXYZ(i,n.x,n.y,n.z);
    // В pmat только одежда с битом 16 принимает цвет куртки.
    if (a.kd?.getX(i)>=16) color.setXYZ(i,tint.r,tint.g,tint.b);
  }
  geometry.setAttribute('position',position);
  geometry.setAttribute('normal',normal);
  geometry.setAttribute('color',color);
  if (a.uv) geometry.setAttribute('uv',a.uv);
  if (a.rm) geometry.setAttribute('rm',a.rm);
  geometry.setIndex(src.index);
  return new T.Mesh(geometry,material);
}

function posed(type,look,material) {
  const car=new GCar(type,{color:'#808080',rims:type==='klassik'?'steel':'alloy',plate:'А 035 КМ 35'});
  const h=new Human(look);
  h.t=0;
  car.civ=true;
  car.npc=h;
  car.sit(h);
  trafficSeat(car,h);
  car.look(1/60);
  car.root.updateMatrixWorld(true);
  driver(car,h,1/60,{pl:{},t:0});
  h.update(1/60,{ground:false});
  car.root.updateMatrixWorld(true);
  const inverse=car.body.matrixWorld.clone().invert();
  const result=freeze(h.mesh,inverse,material,new T.Color(look.tint));
  if (h.accM) result.add(freeze(h.accM,inverse,h.accM.material));
  result.updateMatrixWorld(true);
  return result;
}

export async function writeDrivers(writer) {
  const ids=[...new Set(Object.values(looks).map(o=>o.id))];
  const {live,cam}=Human, detail=DET.v, standalone=!globalThis.document;
  try {
    if (standalone) globalThis.document={createElement:()=>createCanvas(1,1)};
    await loadRigs(ids);
    const fabrics=new Map();
    for (const id of ids) {
      const [map,normalMap]=await Promise.all([texture(id),texture(id,true)]);
      fabrics.set(id,new T.MeshStandardMaterial({map,normalMap,vertexColors:true,
        alphaTest:.4,roughness:.74,side:T.DoubleSide}));
    }
    Human.live=1;
    Human.cam=null;
    DET.v=1;
    for (const [type,look] of Object.entries(looks)) {
      const model=posed(type,look,fabrics.get(look.id));
      await writer.model('driver_'+type,model);
    }
  } finally {
    Human.live=live;
    Human.cam=cam;
    DET.v=detail;
    if (standalone) delete globalThis.document;
  }
}
