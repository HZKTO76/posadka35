// node tools/unreal/inner_frame.mjs [каталог PosadkaData]
// Неподвижная часть под отделяемыми панелями. Одна секция MI_Crash_1
// на машину. Все размеры в локальных сантиметрах UE, +X к передку.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {MathUtils,Vector3} from 'three';
import {TYPES} from '../../js/car.js';
import {hull,openings,Mesher} from '../../js/carmodel.js';
import {refine} from './refine.mjs';

const {smoothstep}=MathUtils;
const surface=1;

function sections(load,name){
  const data=load('meshes/'+name+'.p35'),parts=[];
  if(data.toString('ascii',0,4)!=='P35M'||data.readUInt32LE(4)!==1)throw Error(name);
  let p=12;
  for(let i=0;i<data.readUInt32LE(8);i++){
    const id=data.readUInt32LE(p),nv=data.readUInt32LE(p+4),ni=data.readUInt32LE(p+8);
    p+=12;
    const vertices=data.subarray(p,p+nv*36);p+=nv*36;
    const faces=data.subarray(p,p+ni*4);p+=ni*4;
    parts.push({id,vertices,faces});
  }
  if(p!==data.length)throw Error('Нарушена длина '+name);
  return parts;
}

const reference=hull(TYPES.sarai);

// Свариваем только полностью совпадающие вершины. На кантах и на стыке
// металла с резиной разные нормали и свойства поверхности должны сохраниться.
function assembly(out){
  const keys=new Map(),points=[],indices=[];
  const n=new Vector3();
  function add(x,y,z,nx,ny,nz,r,m,c){
    n.set(nx,ny,nz).normalize();
    if(!Number.isFinite(x+y+z+n.x+n.y+n.z+r+m)||n.lengthSq()<.99)throw Error('Неверная вершина');
    const v=Buffer.allocUnsafe(36);
    v.writeFloatLE(x,0);v.writeFloatLE(y,4);v.writeFloatLE(z,8);
    v.writeFloatLE(n.x,12);v.writeFloatLE(n.y,16);v.writeFloatLE(n.z,20);
    v.writeFloatLE(-12-r,24);v.writeFloatLE(-12-m,28);
    for(let j=0;j<3;j++)v[32+j]=Math.min(255,Math.max(0,Math.round(c[j])));
    v[35]=255; // Все элементы следуют полю кузова, без опор режима тюнинга.
    const key=v.toString('latin1');
    if(!keys.has(key)){keys.set(key,points.length);points.push(v)}
    return keys.get(key);
  }
  function finish(body){
    const [v,f]=refine(Buffer.concat(points),Buffer.from(new Uint32Array(indices).buffer));
    const head=Buffer.alloc(24);
    head.write('P35M');
    [1,1,surface,v.length/36,f.length/4].forEach((n,i)=>head.writeUInt32LE(n,4*i+4));
    fs.writeFileSync(path.join(out,body+'_4.p35'),Buffer.concat([head,v,f]));
    console.log(body,v.length/36,'вершин,',f.length/12,'треугольников');
  }
  return {add,indices,finish};
}

function bay(mesh,H,T,tint,rows,engine){
  // Три опорные плоскости — шов у лобового, ось стаканов и стенка
  // перед нишами фар. Центральную распорку ставим на ось колёс, даже
  // если на новой машине изменился передний свес.
  const hinge=H.z0*100-.7,axle=H.za[0]*100,front=H.hl*100-(T.wagon?8:11.2);
  const strut=reference.za[0]*100;
  const rearScale=(axle-hinge)/(strut-82.8),noseScale=(front-axle)/(202.7-strut);
  const width=(H.w*100-(T.box?4.8:6.5))/80.8;
  const length=x=>axle+(x-strut)*(x<strut?rearScale:noseScale);
  function height(x,y){
    const pos=length(x)*.01;
    const bow=H.bow(y*width*.01/H.taper(pos))*smoothstep(pos,H.hl-.5,H.hl);
    // Отступ от штамповки и боковой завальцовки. Масштабируем высоту
    // от поддона, а не от асфальта, чтобы не опускать опоры за днище.
    const headroom=H.deck(pos+bow)*100-4.6;
    return (headroom-28)/(reference.deck(x*.01)*100-28);
  }
  for(const {id,vertices:v,faces} of engine){
    const paint=rows[id].type==='Paint',ids=[];
    if(!paint&&id!==surface)throw Error('Неизвестный материал двигателя '+id);
    for(let j=0;j<v.length;j+=36){
      const x=v.readFloatLE(j),y=v.readFloatLE(j+4),z=v.readFloatLE(j+8);
      const nx=v.readFloatLE(j+12),ny=v.readFloatLE(j+16),nz=v.readFloatLE(j+20);
      // Обратная транспонированная матрица для изменяемой высоты отсека.
      const sz=height(x,y),a=nz/sz;
      const dx=(height(x+.01,y)-height(x-.01,y))*(z-28)*50;
      const dy=(height(x,y+.01)-height(x,y-.01))*(z-28)*50;
      const color=Array.from(v.subarray(j+32,j+35));
      // Отбортовки и щит в цвет грунта с оттенком заводской эмали.
      if(paint)for(let k=0;k<3;k++)color[k]*=.13+.66*tint[k];
      const r=paint?.52:-12-v.readFloatLE(j+24),m=paint?.18:-12-v.readFloatLE(j+28);
      ids.push(mesh.add(length(x),y*width,28+(z-28)*sz,
        (nx-a*dx)/(x<strut?rearScale:noseScale),(ny-a*dy)/width,a,r,m,color));
    }
    for(let j=0;j<faces.length;j+=4)mesh.indices.push(ids[faces.readUInt32LE(j)]);
  }
}

// Усилитель повторяет выгиб силовой панели под пластиком. Наружная
// полка, два отштампованных ребра, коробки смятия, косынки и закладные.
function impactBar(mesh,H,T,sign){
  const front=sign>0,classic=T.box&&!T.wagon;
  const z=classic?45.5:front?42:40;
  const h=classic?4.1:front?4.7:7.2;
  const w=(H.w-H.r)*100-4;
  const M=new Mesher(),steel=[.155,.178,.195],zinc=[.34,.37,.39],dark=[.044,.051,.057],hole=[.009,.011,.013];
  const box=(u,v,d,sx,sy,sz,c,r=.47,m=.69)=>M.box(u,z+v,sign*d,sx,sy,sz,c,r,m);
  const round=(u,v,d,end,r,t,c,n=10)=>M.cyl([u,z+v,sign*d],[u,z+v,sign*end],r,t,c,.38,.71,n,2);
  const lip=[[-h,-.4],[-h,.85],[-h+.32,1.17],[-h+.65,1.17],[-h+.84,.74],
    [-.55*h,.74],[-.45*h,1.30],[-.25*h,1.30],[-.15*h,.74],[.15*h,.74],
    [.25*h,1.30],[.45*h,1.30],[.55*h,.74],[h-.84,.74],[h-.65,1.17],[h-.32,1.17],[h,.85],[h,-.4]];
  M.grid(32,lip.length-1,(u,t,i,j)=>{
    const [v,d]=lip[j];
    return [(u*2-1)*w,z+v,sign*d,d<1?dark:steel];
  },steel,.44,.65,{flip:!front});
  for(const s of [-1,1]){
    const centre=s*w*.62;
    box(centre,0,-7,11,h*1.7,15,dark);
    box(centre,0,1.34,10,h*1.83,.20,steel);
    box(s*(w-.8),0,.45,1.6,h*1.98,1.87,dark);
    for(const off of [-1,1]){
      box(centre+off*4.65,0,1.48,.53,h*1.72,.20,zinc);
      for(const dy of [-1,1]){
        const u=centre+off*3.15,v=dy*h*.54;
        round(u,v,1.40,1.63,.92,.89,dark,12);
        round(u,v,1.61,2.03,.60,.53,zinc,6);
      }
    }
    for(const f of [.15,.32,.45,.79,.91]){
      const u=s*w*f;
      round(u,0,.70,.84,.69,.75,steel,12);
      round(u,0,.83,.86,.59,.56,hole,12);
    }
  }
  // Координаты Mesher в данном блоке — ширина, высота и глубина в см.
  // Изгиб до расчёта нормалей сохраняет плавные блики вдоль швеллера.
  for(let j=0;j<M.p.length;j+=3){
    const x=M.p[j],d=M.p[j+2];
    const half=H.hl+sign*d*.01;
    M.p[j]=x*H.taper(half);
    M.p[j+2]=100*sign*(half-H.bow(x*.01)*smoothstep(half,H.hl-.5,H.hl));
  }
  if(front)cooler(M,H,T);
  const geo=M.out(30),{position:p,normal:n,color,rm}=geo.attributes,c=new Vector3();
  for(let i=0;i<p.count;i++)
    mesh.indices.push(mesh.add(p.getZ(i),-p.getX(i),p.getY(i),n.getZ(i),-n.getX(i),n.getY(i),
      rm.getX(i),rm.getY(i),c.fromBufferAttribute(color,i).multiplyScalar(255).toArray()));
  geo.dispose();
}

// Соты конденсора и опоры фар остаются на передней панели, даже когда
// замки решётки сорваны. Глубины относительно той же поверхности, что в optics.
function cooler(M,H,T){
  const op=openings(T).f;
  const [,outer,low,high]=op[0];
  const [,border,bottom,top]=T.box?[0,T.wagon?.362:.384,low,high]:op[1];
  const w=border*100-1,h=(top-bottom)*100-1.1,z=(bottom+top)*50;
  const alloy=[.21,.235,.245],fin=[.084,.096,.107],black=[.012,.015,.018];
  const offset=M.p.length;
  const box=(x,y,d,a,b,c,t,r=.48,m=.58)=>M.box(x,y+z,d,a,b,c,t,r,m);
  box(0,0,-6.8,w*2,h,2,black);
  const ribs=Math.round(w*1.4);
  for(let i=-ribs;i<=ribs;i++)box(i*(w-.68)/ribs,0,-5.59,.21,h-.5,.46,fin);
  const bars=Math.max(4,Math.round(h/1.82));
  for(let i=0;i<=bars;i++)box(0,(i/bars-.5)*(h-.5),-5.23,2*w,.32,.45,alloy);
  for(const sign of [-1,1]){
    box(sign*(w-.32),0,-5.1,.73,h,.85,fin);
    const x=sign*(Math.max(border,op[0][0])+outer)*50;
    const y=(low+high)*50-z,R=Math.min(3.5,(high-low)*25);
    const lug=(dx,dy,d,r,c,n=12)=>M.cyl([x+dx,z+y+dy,d-.54],[x+dx,z+y+dy,d],r,r,c,.46,.51,n,2);
    lug(0,0,-6.8,R+.7,fin,20);
    lug(0,0,-6.5,R,black,20);
    lug(0,0,-6.4,R*.55,alloy,12);
    lug(0,0,-6.3,R*.4,black,12);
    for(const a of [-1,1]){
      const u=a*(outer-Math.max(border,op[0][0]))*38;
      box(x+u,y,-6.6,1.7,1.76*R,.48,fin);
      lug(u,.57*R,-5.92,.59,alloy,6);
      lug(u,-.57*R,-5.92,.59,alloy,6);
    }
    for(let i=0;i<2;i++){
      const v=[.012,.014,.016],red=[.32,.043,.021];
      const point=t=>[x+sign*t*2.25,z+y-.4-.65*i-1.96*Math.sin(Math.PI*t/4),-6.1+.95*Math.sin(Math.PI*t/5)];
      for(let j=0;j<5;j++)M.cyl(point(j),point(j+1),.22,.22,i?red:v,.49,.08,6,0);
    }
  }
  for(let i=offset;i<M.p.length;i+=3){
    const x=M.p[i]*.01,y=M.p[i+1]*.01;
    M.p[i]*=H.taper(H.hl);
    M.p[i+2]+=100*(H.hl+H.prof(y,0,'f')-H.bow(x));
  }
}

export function writeInnerFrame(root=fileURLToPath(new URL('../../unreal/Content/PosadkaData/',import.meta.url))){
  const load=name=>fs.readFileSync(path.join(root,name));
  const rows=JSON.parse(load('materials.json'));
  const {vehicles}=JSON.parse(load('runtime/world.json'));
  const out=path.join(root,'panels');
  fs.mkdirSync(out,{recursive:true});
  if(rows[surface].type!=='Surface'||rows[surface].base||rows[surface].normal)
    throw Error('Для внутренних частей нужен MI_1 без карт');

  // Штатный блок с навесным и стаканами, щит, радиатор, АКБ, бачки и жгуты.
  const engine=['mod_hood_6','mod_boost_0','mod_air_0'].flatMap(name=>sections(load,name));
  for(const {body,type} of vehicles){
    const T=TYPES[type],H=hull(T);
    const paint=sections(load,body).find(s=>rows[s.id].type==='Paint');
    if(!paint)throw Error('Нет заводской эмали '+body);
    const mesh=assembly(out);
    bay(mesh,H,T,rows[paint.id].paintColor,rows,engine);
    for(const sign of [1,-1])impactBar(mesh,H,T,sign);
    mesh.finish(body);
  }
}
if(process.argv[1]&&path.resolve(process.argv[1])===fileURLToPath(import.meta.url))writeInnerFrame(process.argv[2]);
