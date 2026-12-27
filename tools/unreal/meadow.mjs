// Участки живого грунта на реальном рельефе Харовска. В p35f идут только
// свободные корни. Модели и повороты выбирает PosadkaFlora при движении.
import fs from 'node:fs';
import path from 'node:path';
import { Roadbed } from '../../js/roadbed.js';

const hash=(i,j,k)=>{
  let n=Math.imul(i,374761393)+Math.imul(j,668265263)+Math.imul(k,1274126177);
  n=Math.imul(n^(n>>>13),1274126177);
  return ((n^(n>>>16))>>>0)/4294967296;
};
const clamp=t=>Math.max(0,Math.min(1,t));
const ease=t=>t*t*(3-2*t);
function noise(x,y,s){
  const u=Math.floor(x),v=Math.floor(y),a=ease(x-u),b=ease(y-v);
  return (1-b)*((1-a)*hash(u,v,s)+a*hash(u+1,v,s))+b*((1-a)*hash(u,v+1,s)+a*hash(u+1,v+1,s));
}

// Площадки подъездов и нижние ступени в P35M остаются свободными даже
// там, где нет коллайдера. Геометрия площадки соответствует js/flora.js.
function entrances(W){
  const cells=new Map();
  for(const yard of W.yds||[])for(const e of yard.ents){
    const x=e.x+e.nx*1.2,z=e.z+e.nz*1.2;
    for(let i=Math.floor((x-3.8)/8);i<=(x+3.8)/8;i++)
      for(let j=Math.floor((z-3.8)/8);j<=(z+3.8)/8;j++){
        const k=i*4096+j;
        if(!cells.has(k))cells.set(k,[]);
        cells.get(k).push(e);
      }
  }
  return (x,z)=>{
    const list=cells.get(Math.floor(x/8)*4096+Math.floor(z/8));
    return list?.some(e=>{
      const a=x-e.x,b=z-e.z;
      return Math.abs(a*e.nz-b*e.nx)<1.94 && Math.abs(a*e.nx+b*e.nz-1.2)<1.84;
    })||false;
  };
}

// В hardSurface входят асфальт и тротуары. Границы грунтовых съездов и
// ж/д насыпи берём из реальных треугольников, в том числе у путей станции.
function dirtLayer(W){
  const bed=new Roadbed();
  for(const c of W.chunks.values())for(const level of ['big','small','near'])
    for(const m of c[level])if(m.isMesh && m.material===W.mats.dirt){
      const g=m.geometry.clone().applyMatrix4(m.matrixWorld);
      bed.add({p:g.attributes.position.array,i:g.index.array},0);
    }
  return bed;
}

const ring=Array.from({length:8},(_,i)=>[Math.cos(i*Math.PI/4),Math.sin(i*Math.PI/4)]);
function soil({WD:d,dirt},x,z,margin){
  if(d.paved(x,z,margin) || d.hardSurface(x,z) || dirt.surface(x,z,-1000,true))return false;
  if(d.railDist(x,z)<34 || d.roadDist(x,z)<14)
    for(const [a,b] of ring)if(dirt.surface(x+a*margin,z+b*margin,-1000,true))return false;
  if(d.roadDist(x,z)<14)
    for(const [a,b] of ring)if(d.hardSurface(x+a*margin,z+b*margin))return false;
  return true;
}

// Старое ограничение по абсолютной высоте оставляло сухие кварталы на востоке
// без растительности. Проверяем действительную границу воды в русле Кубены.
export function lowerGroves(ctx){
  const {W,WD:d}=ctx,nearStairs=entrances(W);
  ctx.dirt=dirtLayer(W);
  const extra=new Map(),occupied=new Map();
  const mark=(x,z)=>{
    const k=Math.floor(x/8)*4096+Math.floor(z/8);
    if(!occupied.has(k))occupied.set(k,[]);
    occupied.get(k).push([x,z]);
  };
  const vacant=(x,z,r)=>{
    for(let j=Math.floor((z-r)/8);j<=(z+r)/8;j++)
      for(let i=Math.floor((x-r)/8);i<=(x+r)/8;i++){
        const list=occupied.get(i*4096+j);
        if(list?.some(([u,v])=>(u-x)**2+(v-z)**2<r*r))return false;
      }
    return true;
  };
  for(const set of W.tset)if(set.k!=='weed')for(const [x,,z] of set.m)mark(x,z);
  const protectedPlaces=Object.values(W.poi).filter(p=>Number.isFinite(p.x+p.z));
  for(let j=Math.floor(d.BZ0/6);j*6<d.BZ1;j++)for(let i=Math.floor(d.BX0/6);i*6<d.BX1;i++){
    const x=(i+hash(i,j,42))*6,z=(j+hash(i,j,43))*6,y=d.height(x,z);
    if(y> -1.18 || d.depth(x,z)>0 || d.roadDist(x,z)>51 || d.railDist(x,z)<9)continue;
    const edge=d.edgeDist(x,z);
    if(edge<1.6 || !soil(ctx,x,z,1.45) || nearStairs(x,z) ||
       protectedPlaces.some(p=>(x-p.x)**2+(z-p.z)**2<13**2))continue;
    const field=noise(x*.041,z*.041,80);
    if(hash(i,j,44)>.16+.58*field || !d.free(x,z,1.86))continue;
    const bush=hash(i,j,45)<.32;
    if(!vacant(x,z,bush?2.8:6.1) || (!bush && edge<2.8))continue;
    const k=bush?'bush':hash(i,j,46)<.78?'birch':'spruce';
    const v=Math.floor(hash(i,j,47)*W.treeT[k].length);
    const ck=Math.floor(x/260)+','+Math.floor(z/260),tag=k+v+'|'+ck;
    if(!extra.has(tag))extra.set(tag,{k,v,ck,m:[]});
    const scale=bush?.59+.62*hash(i,j,48):.67+.43*hash(i,j,48);
    extra.get(tag).m.push([x,y-.06,z,scale,hash(i,j,49)*Math.PI*2]);
    mark(x,z);
  }
  return [...extra.values()];
}

export function writeMeadow(dir,ctx){
  const {W,WD:d}=ctx,nearStairs=entrances(W);
  const out=Buffer.alloc(12),blocks=[],counts=Array(6).fill(0);
  out.write('P35F');out.writeUInt32LE(1,4);
  for(let by=Math.floor(-d.BX1/16);by*16< -d.BX0;by++)
    for(let bx=Math.floor(d.BZ0/16);bx*16<d.BZ1;bx++){
      const page=Buffer.alloc(4+256*6);
      let any=false;
      page.writeInt16LE(bx,0);page.writeInt16LE(by,2);
      for(let k=0;k<256;k++){
        const i=bx*16+k%16,j=by*16+(k>>4);
        const a=24+Math.floor(hash(i,j,1)*208),b=24+Math.floor(hash(i,j,2)*208);
        const x=-j-b/256,z=i+a/256;
        if(x<d.BX0 || x>d.BX1 || z<d.BZ0 || z>d.BZ1)continue;
        const road=d.roadDist(x,z),wood=d.inForest(x,z);
        // На бездорожье оставляем редкие группы травы, сгущая их у домов и обочин.
        const s=hash(i,j,3);
        if(road>=55 && s>.48 || wood && s>.6)continue;
        if(d.railDist(x,z)<5.5 || d.depth(x,z)>.001 || nearStairs(x,z))continue;
        const edge=road>20?14:d.edgeDist(x,z);
        if(edge<.63 || !soil(ctx,x,z,.64) || !d.free(x,z,.53))continue;
        const y=d.height(x,z);
        if(Math.abs(d.surf0(x,z)-y)>.045)continue;
        const field=.65*noise(x*.085,z*.085,7)+.35*noise(x*.31,z*.31,8);
        const rough=clamp((edge-.68)/3.8);
        const sunny=clamp((field-.19)*1.5+.29*hash(i,j,10));
        const vigor=(.44+.56*rough)*sunny;
        const pebble=edge<2.3 && hash(i,j,5)<.47*(1.-rough);
        if(!pebble && field<.33 && hash(i,j,6)<.72)continue;
        const type=pebble?5:edge>5 && vigor>.72 && hash(i,j,9)<.08?4:
          field>.55 && hash(i,j,12)<vigor*.72?3:0;
        const off=4+6*k;
        counts[type]++;any=true;
        page[off]=a;page[off+1]=b;
        page.writeInt16LE(Math.round(y*1000),off+2);
        page[off+4]=1+Math.round((pebble?hash(i,j,13):vigor)*254);
        page[off+5]=type;
      }
      if(any)blocks.push(page);
    }
  out.writeUInt32LE(blocks.length,8);
  fs.mkdirSync(path.join(dir,'runtime'),{recursive:true});
  fs.writeFileSync(path.join(dir,'runtime','flora.bin'),Buffer.concat([out,...blocks]));
  console.log('Живой грунт',blocks.length,'блоков, точки по типам',counts);
}
