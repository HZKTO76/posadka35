// Царёв — тело LOD0 и лицо из катсцен. Экспорт в системе координат Human, метры.
import {fileURLToPath} from 'node:url';
import path from 'node:path';
import fs from 'node:fs';
import {loadImage,createCanvas} from '@napi-rs/canvas';
import '../test/reg.mjs';

const root=fileURLToPath(new URL('../../',import.meta.url));
const T=await import('three');
export async function actor() {
  globalThis.document={createElement:()=>createCanvas(2,2)};
  globalThis.fetch=async p=>new Response(await fs.promises.readFile(path.join(root,p)));
  const {Human,LOOK}=await import('../../js/human.js');
  const {loadPeople,accGeo}=await import('../../js/people.js');
  const {Face,loadCine}=await import('../../js/face.js');
  const {FACES}=await import('../../js/cine.js');
  await loadPeople({det:2},['hero']);
  const h=new Human(LOOK.hero);
  // Тестовый запуск города прогревает кэш Human на small_tex. У оправы
  // в этой версии только 36 сегментов. Для ПК берём полные 72 напрямую.
  h.accM.geometry=accGeo(h.look,h.P,h.bones.indexOf(h.b('head')));
  const f=new Face(h,await loadCine('hero'),{...FACES.hero,seed:7});
  return {h,f};
}

const clamp=v=>Math.max(0,Math.min(1,v));
const smooth=(a,b,x)=>{const t=clamp((x-a)/(b-a));return t*t*(3-2*t)};
const vec=(a,i)=>new T.Vector3().fromBufferAttribute(a,i);
const byte=x=>Math.round(255*clamp(x));
const rgba=(color,rough)=>[...color.toArray(),rough].map(byte);

// В шейдере катсцен две перекрывающиеся развёртки. Сохраняем полный затылок,
// шею и уши, накладываем по альфе фотофактуру на её родной участок.
const faceHeight=.8125;
async function textures(dir,{bx,fu}) {
  fs.mkdirSync(dir,{recursive:true});
  const image=name=>loadImage(path.join(root,'ppl/hero'+name+'.webp'));
  const save=(c,file)=>fs.writeFileSync(path.join(dir,file+'.png'),c.toBuffer('image/png'));
  for(const [src,out] of [['c','body'],['n','body_n']]) {
    const im=await image(src), c=createCanvas(im.width,im.height);
    c.getContext('2d').drawImage(im,0,0);
    save(c,out);
  }
  for(const [src,out,w,h,base] of [['_fc','face',2048,4096,null],['_fn','face_n',2048,4096,'#8080ff'],['_fr','face_r',1024,2048,'#8fff00']]) {
    const c=createCanvas(w,h), ctx=c.getContext('2d');
    const height=h*faceHeight;
    if(base){ctx.fillStyle=base;ctx.fillRect(0,0,w,h)}
    else ctx.drawImage(await image('_hc'),0,0,w,height);
    const x=w/(bx[1]-bx[0]),y=height/(bx[3]-bx[2]);
    const rect=[(fu[0]-bx[0])*x,(fu[2]-bx[2])*y,(fu[1]-fu[0])*x,(fu[3]-fu[2])*y];
    const im=await image(src);
    if(!base)ctx.drawImage(im,...rect);
    else {
      const tmp=createCanvas(im.width,im.height), g=tmp.getContext('2d');
      g.drawImage(im,0,0);
      g.globalCompositeOperation='destination-in';
      g.drawImage(await image('_fc'),0,0,im.width,im.height);
      ctx.drawImage(tmp,...rect);
    }
    // UV шеи и внутренней поверхности век в MakeHuman лежат за пределами
    // bx. Заполняем полосу снизу микрорельефом со щеки во всех трёх картах.
    const tw=w/6,th=(h-height)/3;
    for(let i=0;i<6;i++)for(let j=0;j<3;j++){
      ctx.save();
      ctx.translate((i+i%2)*tw,height+(j+j%2)*th);
      ctx.scale(i%2?-1:1,j%2?-1:1);
      ctx.drawImage(im,im.width*.492,im.height*.214,im.width*.168,im.height*.126,
        0,0,tw+.5,th+.5);
      ctx.restore();
    }
    save(c,out);
  }
}

// Неиспользуемые вершины из запасных LOD сюда не попадают. Один индекс
// задаёт и положение, и разрыв касательных на шве развёртки.
function indexed(g,vertex) {
  const verts=[],indices=[],map=new Map();
  for(const i of g.index.array){
    if(!map.has(i)){map.set(i,verts.length);verts.push(vertex(i,g.attributes))}
    indices.push(map.get(i));
  }
  return {verts,indices};
}
function weights(joints,weights,i,map) {
  const bones=[],w=[];
  for(let j=0;j<4;j++){
    bones.push(map?.[joints.getComponent(i,j)]??joints.getComponent(i,j));
    w.push(byte(weights.getComponent(i,j)));
  }
  w[w.indexOf(Math.max(...w))]+=255-w.reduce((a,b)=>a+b,0);
  if(w.some(v=>v<0||v>255)||bones.some(b=>b<0||b>=25))throw Error('Некорректный вес');
  return [...bones,...w];
}
function garment(h) {
  return indexed(h.mesh.geometry,(i,a)=>{
    const kind=a.kd.getX(i)%16;
    return {p:vec(a.position,i),n:vec(a.normal,i),uv:[a.uv.getX(i),1-a.uv.getY(i)],
      c:[byte([.5,.90,.40,.52,.05,.56,.95][kind]),0,0,255],
      links:weights(a.skinIndex,a.skinWeight,i)};
  });
}
const mm=(p,f)=>p.add(new T.Vector3(0,f.D.h.eye[1],0)).multiplyScalar(.001);
function faceUV(a,i) {
  const x=a.huv.getX(i),y=1-a.huv.getY(i);
  const u=.64+.36*x,v=.17+.70*y;
  if (u<.6) {
    const band=u<.2?(v-.36)/.104:v/.20;
    return [.005+.99*clamp(u/.55),faceHeight+.002+(1-faceHeight-.004)*clamp(band)];
  }
  return [Math.max(.002,Math.min(.998,x)),Math.max(.001,Math.min(faceHeight-.001,faceHeight*y))];
}
function skin(f) {
  return indexed(f.geo,(i,a)=>{
    const local=vec(a.position,i),ao=.06+.94*a.aAO.getX(i);
    const socket=Math.exp(-(((Math.abs(local.x)-31)*.049)**2+((local.y+1)*.071)**2));
    const fringe=smooth(38,61,local.y)*smooth(86,140,local.z);
    const neck=(1-smooth(-177,-90,local.y))*smooth(20,86,local.z);
    const e=f.eyes[local.x>0?0:1],x=local.x-e.c[0],y=local.y-e.c[1];
    const curve=q=>y-q.x-x*(q.y+x*q.z);
    const up=curve(e.m.uLu.value),down=curve(e.m.uLd.value);
    const span=(1-smooth(10,16,Math.abs(x)))*smooth(4,11,local.z-e.c[2]);
    const lash=1-smooth(.26,1.66,Math.abs(up));
    const fold=1-smooth(.08,1.45,Math.abs(up-3.3));
    const rim=1-smooth(.15,1.55,Math.abs(down+.2));
    const lip=Math.hypot((Math.abs(local.x)-10)*.080,(local.y+58)*.23);
    const beard=(1-smooth(.27,1.18,lip))*smooth(148,162,local.z);
    const shade=(1-.25*fringe-.28*neck)*(1-.78*smooth(.03,.19,a.aH.getX(i)))*
      (1-.125*beard)*(1-span*(.40*lash+.21*fold+.16*rim));
    const rgb=[.72,1.05,1.18].map((pow,j)=>byte(ao**pow*shade*(1-[.14,.20,.19][j]*socket)));
    return {p:mm(local,f),n:vec(a.normal,i),uv:faceUV(a,i),
      c:[...rgb,byte(1-.95*smooth(.021,.13,a.aH.getX(i)))],links:weights(a.sI,a.sW,i,f.bones)};
  });
}
function eyes(f) {
  const iris=new T.Color(f.o.iris);
  return combine(f.eyes.map(e=>indexed(e.me.geometry,(i,a)=>{
    const p=vec(a.position,i), r=Math.hypot(p.x,p.y), phi=Math.atan2(p.y,p.x);
    const gaze=f.gzE[e.c[0]>0?0:1];
    const rot=new T.Euler(gaze.y,gaze.x,0,'YXZ');
    const beam=.88+.17*Math.sin(phi*33+r)+.11*Math.cos(phi*109-r*.9);
    const limb=1-.71*smooth(4.7,5.85,r);
    const sclera=new T.Color(.41,.34,.315).multiplyScalar(1-.68*smooth(6,12,r));
    const c=iris.clone().multiplyScalar(beam*limb).lerp(sclera,smooth(5.75,6.13,r))
      .lerp(new T.Color(.002,.001,.001),1-smooth(2.17,2.62,r));
    const upper=smooth(-1,5,p.y);
    c.multiplyScalar(1-.60*upper);
    return {p:mm(p.applyEuler(rot).add(new T.Vector3(...e.c)),f),n:vec(a.normal,i).applyEuler(rot),c:rgba(c,.12),links:[e.c[0]>0?25:26,0,0,0,255,0,0,0]};
  })));
}
function combine(parts) {
  const verts=[],indices=[];
  for(const part of parts){
    const off=verts.length;
    for(const v of part.verts)verts.push(v);
    for(const i of part.indices)indices.push(i+off);
  }
  return {verts,indices};
}
// Из исходных корней берём пучки. Поперечная ось привязана к поверхности
// головы, поэтому причёска не поворачивается вместе с камерой.
function hair(f,k) {
  const R=f.hr[k],q=R.me.geometry.attributes.iQ,u=R.me.material.uH;
  const [curl,fall,noise,taper]=u.uK.value.toArray();
  const verts=[],indices=[],scalp=k==='scalp',steps=scalp?3:k==='beard'?1:2;
  for(let i=0;i<R.n;i+=scalp?5:1){
    const len=q.getX(i),rand=q.getZ(i);
    if(len<=0)continue;
    const p=vec(R.iP,i),d=vec(R.iD,i).normalize(),n=vec(R.iN,i).normalize();
    const width=u.uW.value*(scalp?5.4:k==='beard'?2.1:1.85);
    const side=d.clone().cross(n).normalize().applyAxisAngle(d,(rand-.5)*1.24);
    const color=u.uC0.value.clone().lerp(u.uC1.value,q.getY(i)*.85);
    for(let j=0;j<=steps;j++) {
      const t=j/steps,root=verts.length;
      const center=p.clone().addScaledVector(d,len*t).addScaledVector(n,len*curl*t*(1-t*.9)-.055);
      center.y-=len*fall*t*t;
      center.addScaledVector(side,len*noise*Math.sin(t*2.6+rand*40)*(rand-.5)*2*t);
      // Пряди рассеивают блик по разным направлениям даже при соседних корнях.
      const normal=n.clone().addScaledVector(d,.12*t).addScaledVector(side,.82*(rand-.5)).normalize();
      const c=rgba(color.clone().multiplyScalar(.58+.48*t),scalp?.70+.12*rand:.74);
      for(const s of [-.5,.5])verts.push({p:mm(center.clone().addScaledVector(side,s*width*(1-taper*t)),f),n:normal,c});
      if(j)indices.push(root-2,root-1,root,root-1,root+1,root);
    }
  }
  return {verts,indices};
}
function sections({h,f}) {
  // Разрезы глаз отличаются по высоте. Коррекция как в Face.perform.
  f.gzE=f.eyes.map((e,i)=>({x:-Math.sign(e.c[0])*f.o.gazeIn,y:f.o.gazeY+(i?-.039:.039)}));
  const rest=blink=>{
    f.clear();f.add('smile',.135);f.add('squint',.18);
    f.add('blink',.115+.885*blink);f.compute();
  };
  const expression=blink=>{rest(blink);return [skin(f),hair(f,'lash')]};
  const [face,lash]=expression(0),[closed,lids]=expression(1);
  for(const [base,end] of [[face,closed],[lash,lids]]) {
    base.verts.forEach((v,i)=>{
      const b=end.verts[i];
      if(v.p.distanceToSquared(b.p)>1e-12||v.n.distanceToSquared(b.n)>1e-6)
        v.delta=[...b.p.clone().sub(v.p).toArray(),...b.n.clone().sub(v.n).toArray()];
    });
  }
  rest(0);
  const glasses=indexed(h.accM.geometry,(i,a)=>({p:vec(a.position,i),n:vec(a.normal,i),
    c:rgba(new T.Color().fromBufferAttribute(a.color,i),a.rm.getX(i))}));
  const teeth=indexed(f.te.gg,(i,a)=>({p:mm(vec(a.position,i),f),n:vec(a.normal,i),
    c:rgba(new T.Color().fromBufferAttribute(a.color,i).multiplyScalar(.23),.35)}));
  return [garment(h),face,lash,eyes(f),combine(['scalp','brow','beard'].map(k=>hair(f,k))),teeth,glasses];
}

// dP/du для tangent space. Инверсия V компенсируется на импорте normal map.
function tangents({verts,indices}) {
  const t=new T.Vector3(),s=new T.Vector3();
  for(const v of verts){v.t=new T.Vector3();v.b=new T.Vector3()}
  if(verts[0].uv)for(let i=0;i<indices.length;i+=3) {
    const a=verts[indices[i]],b=verts[indices[i+1]],c=verts[indices[i+2]];
    const x=b.uv[0]-a.uv[0],y=b.uv[1]-a.uv[1],u=c.uv[0]-a.uv[0],v=c.uv[1]-a.uv[1],d=x*v-y*u;
    if(Math.abs(d)<1e-13)continue;
    const ab=t.subVectors(b.p,a.p),ac=s.subVectors(c.p,a.p);
    for(const p of [a,b,c]) {
      p.t.addScaledVector(ab,v/d).addScaledVector(ac,-y/d);
      p.b.addScaledVector(ac,x/d).addScaledVector(ab,-u/d);
    }
  }
  for(const {t,n} of verts){
    if(n.lengthSq()<.001)n.set(0,1,0);
    n.normalize();
    t.addScaledVector(n,-n.dot(t));
    if(t.lengthSq()<1e-12)t.set(Math.abs(n.x)<.8?1:0,0,Math.abs(n.x)<.8?0:1).cross(n);
    t.normalize();
  }
}
export function rig(model){
  const parts=sections(model),header=Buffer.alloc(36);
  header.write('P35H');header.writeUInt32LE(2,4);header.writeUInt32LE(parts.length,8);
  // Для поворота роговиц вокруг геометрического центра, раздельно от век.
  for(const e of model.f.eyes) {
    const center=mm(new T.Vector3(...e.c),model.f).toArray();
    center.forEach((x,i)=>header.writeFloatLE(x,(e.c[0]>0?12:24)+4*i));
  }
  const chunks=[header];
  for(const part of parts){
    const {verts,indices}=part;
    tangents(part);
    const morph=verts.reduce((n,v)=>n+Number(!!v.delta),0);
    console.log('Царёв',verts.length,indices.length/3,morph);
    const b=Buffer.alloc(12+60*verts.length+indices.length*4+morph*28);
    let off=0;
    const uint=x=>{off=b.writeUInt32LE(x,off)};
    const floats=list=>{for(const n of list){if(!Number.isFinite(n))throw Error('Ошибка геометрии');off=b.writeFloatLE(n,off)}};
    uint(verts.length);uint(indices.length);uint(morph);
    for(const v of verts){
      floats(v.p.toArray());floats(v.n.toArray());floats(v.t.toArray());
      floats([v.n.clone().cross(v.t).dot(v.b)<0?-1:1,...v.uv??[0,0]]);
      b.set(v.c,off);b.set(v.links??[4,0,0,0,255,0,0,0],off+4);off+=12;
    }
    indices.forEach(uint);
    verts.forEach((v,i)=>{if(v.delta){uint(i);floats(v.delta)}});
    if(off!==b.length)throw Error('Ошибка размера');
    chunks.push(b);
  }
  return Buffer.concat(chunks);
}
export async function exportHero(dir){
  const model=await actor(),rt=path.join(dir,'runtime');
  const {gait}=await import('./gait.mjs');
  fs.mkdirSync(rt,{recursive:true});
  fs.writeFileSync(path.join(rt,'hero.rig'),rig(model));
  fs.writeFileSync(path.join(rt,'hero.gait'),gait(model.h));
  await textures(path.join(dir,'hero'),model.f.D.h);
}
if(process.argv[1]===fileURLToPath(import.meta.url))
  await exportHero(process.env.POSADKA_DATA||path.join(root,'unreal/Content/PosadkaData'));
