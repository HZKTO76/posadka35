// Независимая проекция корней P35F на треугольники участков P35M в мировых метрах UE.
// node tools/test/unreal-groves.mjs [каталог PosadkaData]
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';

const root=process.argv[2]??fileURLToPath(new URL('../../unreal/Content/PosadkaData/',import.meta.url));
const read=name=>fs.readFileSync(path.join(root,name));
const {tiles,meadow}=JSON.parse(read('runtime/world.json'));
const materials=JSON.parse(read('materials.json'));
const flora=read('runtime/flora.bin');
const stride=4+256*6;
assert.equal(flora.toString('ascii',0,4),'P35F');
assert.equal(flora.readUInt32LE(4),1);
const blocks=flora.readUInt32LE(8);
assert(blocks>0 && flora.length===12+blocks*stride);
assert.deepEqual(meadow,Array.from({length:6},(_,i)=>'tuft_'+i));
const counts=()=>Array(6).fill(0);
const total=counts(),onRoad=counts(),onDirt=counts(),onMark=counts(),missing=counts();
// Границы города из js/world.js. +X UE соответствует Z в Three, +Y UE смотрит в сторону -X.
const x0=-1560,x1=1325,y0=-1575,y1=1965;
const bx0=x0>>4,by0=y0>>4,width=(x1>>4)-bx0+1;
const lookup=new Int32Array(width*((y1>>4)-by0+1)).fill(-1);
const flags=new Uint8Array(256*blocks);
const soil=1,paved=2,dirt=4,mark=8;
const hit={ground:soil,road:paved,dirt,mark};
const tris={ground:0,road:0,dirt:0,mark:0};

// Корень с нулём в графе типа — один из трёх видов газона, как в PosadkaFlora::Field::Emit.
function grass(x,y){
  let n=Math.imul(-y-1,374761393)+Math.imul(x,668265263)+Math.imul(11,1274126177);
  n=Math.imul(n^(n>>>13),1274126177);
  return Math.floor(3*((n^(n>>>16))>>>0)/4294967296);
}
for(let block=0;block<blocks;block++){
  const off=12+stride*block,bx=flora.readInt16LE(off),by=flora.readInt16LE(off+2);
  assert(bx>=bx0 && bx<=x1>>4 && by>=by0 && by<=y1>>4);
  const key=(by-by0)*width+bx-bx0;
  assert.equal(lookup[key],-1);
  lookup[key]=block;
  let roots=0;
  for(let j=0;j<256;j++){
    const pos=off+4+6*j;
    if(!flora[pos+4]){
      assert(!(flora[pos]|flora[pos+1]|flora[pos+2]|flora[pos+3]|flora[pos+5]));
      continue;
    }
    const x=bx*16+(j&15),y=by*16+(j>>4),id=flora[pos+5];
    assert(x>=x0 && x<x1 && y>=y0 && y<y1);
    assert(flora[pos]>=24 && flora[pos]<=231 && flora[pos+1]>=24 && flora[pos+1]<=231);
    assert(id===0 || id===3 || id===4 || id===5);
    total[id||grass(x,y)]++;
    roots++;
  }
  assert(roots>0);
}
// Отдельный индекс для статичных стволов. Деревья за пределами игровой
// области тоже опираются на P35M. Учитываем радиус коллизии из js/world.js.
const trunks=[],grid=new Map();
let staticCount=0,maxRadius=0;
const colliders=new Map();
for(const tile of tiles)for(const {mesh,instances,trunk} of tile.foliage){
  // Та же граница, что при запекании простой коллизии в PosadkaBake.
  if(!colliders.has(mesh)){
    const proto=read('meshes/'+mesh+'.p35');
    colliders.set(mesh,mesh.startsWith('nature_') && proto.readUInt32LE(8)>1);
  }
  assert.equal(trunk,colliders.get(mesh),mesh+' неверная коллизия ствола');
  assert.equal(typeof trunk,'boolean');
  for(const pose of instances){
    assert(pose.length===5 && pose.every(Number.isFinite));
    const [x,y,z,,scale]=pose;
    assert(scale>=.05 && scale<=3);
    staticCount++;
    if(!trunk)continue;
    const t={x:x*.01,y:y*.01,z:z*.01,r:.22*scale,depth:Infinity,error:Infinity,inside:0,overlap:0};
    maxRadius=Math.max(maxRadius,t.r);
    const key=Math.floor(t.x/8)+4096*Math.floor(t.y/8);
    if(!grid.has(key))grid.set(key,[]);
    grid.get(key).push(t);
    trunks.push(t);
  }
}
function touches(t,x,y,u,v){
  const dx=t.x-x,dy=t.y-y;
  const a=Math.max(0,Math.min(1,(dx*u+dy*v)/(u*u+v*v)));
  return (dx-u*a)**2+(dy-v*a)**2<=t.r*t.r;
}
const examples=[];
let maxError=0,dirtLow=Infinity,dirtHigh=-Infinity;
function triangle(mask,ax,ay,az,bx,by,bz,cx,cy,cz){
  const u=bx-ax,v=by-ay,w=cx-ax,s=cy-ay,det=u*s-v*w;
  if(Math.abs(det)<1e-10)return;
  const xmin=Math.min(ax,bx,cx),xmax=Math.max(ax,bx,cx),ymin=Math.min(ay,by,cy),ymax=Math.max(ay,by,cy);
  const left=Math.max(x0,Math.floor(xmin)),right=Math.min(x1,Math.ceil(xmax));
  const bottom=Math.max(y0,Math.floor(ymin)),top=Math.min(y1,Math.ceil(ymax));
  for(let j=Math.floor((ymin-maxRadius)/8);j<=(ymax+maxRadius)/8;j++)
    for(let i=Math.floor((xmin-maxRadius)/8);i<=(xmax+maxRadius)/8;i++){
      const list=grid.get(i+j*4096);
      if(!list)continue;
      for(const t of list){
        if(t.x<xmin-t.r || t.x>xmax+t.r || t.y<ymin-t.r || t.y>ymax+t.r)continue;
        const dx=t.x-ax,dy=t.y-ay;
        const a=(dx*s-dy*w)/det,b=(dy*u-dx*v)/det;
        const inside=a>=-1e-8 && b>=-1e-8 && a+b<=1+1e-8;
        if(mask===soil){
          // Над основным грунтом бывают отдельные грядки и откосы с тем
          // же материалом. Ищем опору на высоте корня базовой сетки.
          if(inside){
            const depth=az+(bz-az)*a+(cz-az)*b-t.z;
            const error=Math.min(Math.abs(depth-.05),Math.abs(depth-.06));
            if(error<t.error){t.depth=depth;t.error=error;}
          }
        }else{
          if(inside)t.inside|=mask;
          if(inside || touches(t,ax,ay,u,v) || touches(t,ax,ay,w,s) || touches(t,bx,by,cx-bx,cy-by))
            t.overlap|=mask;
        }
      }
    }
  for(let y=bottom;y<top;y++){
    const row=((y>>4)-by0)*width-bx0,base=(y&15)*16;
    for(let x=left;x<right;x++){
      const block=lookup[row+(x>>4)];
      if(block<0)continue;
      const j=base+(x&15),off=16+block*stride+6*j;
      if(!flora[off+4])continue;
      const dx=x+flora[off]/256-ax,dy=y+flora[off+1]/256-ay;
      const a=(dx*s-dy*w)/det,b=(dy*u-dx*v)/det;
      if(a< -1e-8 || b< -1e-8 || a+b>1+1e-8)continue;
      const index=block*256+j;
      if(mask===soil){
        const error=Math.abs((az+(bz-az)*a+(cz-az)*b)*1000-flora.readInt16LE(off+2));
        if(error>.51)continue;
        maxError=Math.max(error,maxError);
      }
      if(mask===dirt){
        const gap=(az+(bz-az)*a+(cz-az)*b)*1000-flora.readInt16LE(off+2);
        dirtLow=Math.min(dirtLow,gap);
        dirtHigh=Math.max(dirtHigh,gap);
      }
      flags[index]|=mask;
    }
  }
}
function mesh(key,center){
  assert.match(key,/^(city|detail)_\d+$/);
  const m=read('meshes/'+key+'.p35');
  assert.equal(m.toString('ascii',0,4),'P35M');
  assert.equal(m.readUInt32LE(4),1);
  const sections=m.readUInt32LE(8);
  let pos=12;
  for(let i=0;i<sections;i++){
    const mat=materials[m.readUInt32LE(pos)],n=m.readUInt32LE(pos+4),ni=m.readUInt32LE(pos+8);
    const begin=pos+12,indices=begin+36*n;
    pos=indices+4*ni;
    assert(mat && n>0 && ni>0 && ni%3===0 && pos<=m.length);
    const kind=mat.ground?'ground':mat.roadSurface;
    if(!kind)continue;
    assert(hit[kind]);
    tris[kind]+=ni/3;
    const p=new Float64Array(n*3);
    for(let j=0;j<n;j++){
      for(let k=0;k<3;k++){
        const x=(m.readFloatLE(begin+36*j+4*k)+center[k])*.01;
        assert(Number.isFinite(x));
        p[j*3+k]=x;
      }
    }
    for(let j=indices;j<pos;j+=12){
      const a=3*m.readUInt32LE(j),b=3*m.readUInt32LE(j+4),c=3*m.readUInt32LE(j+8);
      assert(a<p.length && b<p.length && c<p.length);
      triangle(hit[kind],p[a],p[a+1],p[a+2],p[b],p[b+1],p[b+2],p[c],p[c+1],p[c+2]);
    }
  }
  assert.equal(pos,m.length);
}
for(const t of tiles)for(const key of [t.mesh,t.deco])if(key)mesh(key,t.center);
for(let block=0;block<blocks;block++){
  const p=12+block*stride,bx=flora.readInt16LE(p),by=flora.readInt16LE(p+2);
  for(let j=0;j<256;j++){
    const off=p+4+6*j;
    if(!flora[off+4])continue;
    const f=flags[block*256+j];
    if(f===soil)continue;
    const x=bx*16+(j&15),y=by*16+(j>>4),id=flora[off+5]||grass(x,y);
    if(!(f&soil))missing[id]++;
    if(f&paved)onRoad[id]++;
    if(f&dirt)onDirt[id]++;
    if(f&mark)onMark[id]++;
    if(examples.length<8)examples.push({id,f,x:x+flora[off]/256,y:y+flora[off+1]/256,z:flora.readInt16LE(off+2)/1000});
  }
}
console.log({blocks,tris,total,onRoad,onDirt,onMark,missing,maxErrorMm:maxError.toFixed(4)});
const trees=trunks.length;
const overlap=mask=>trunks.filter(t=>t.overlap&mask).length;
const center=mask=>trunks.filter(t=>t.inside&mask).length;
// Стандартное заглубление 5 см, в lowerGroves() — 6 см. Формат JSON
// округляет координаты до 0,01 см. Допуск на склон — 0,2 мм.
const invalid=trunks.filter(t=>t.error>.0002);
const collisions=trunks.filter(t=>t.overlap&(paved|dirt|mark));
console.log({staticCount,trees,centerRoad:center(paved),centerDirt:center(dirt),overlapRoad:overlap(paved),
  overlapDirt:overlap(dirt),overlapMark:overlap(mark),invalid:invalid.length,
  maxErrorMm:(1000*trunks.reduce((n,t)=>Math.max(n,t.error),0)).toFixed(3)});
if(dirtLow<=dirtHigh)console.log({dirtLow,dirtHigh});
if(invalid.length)console.log(invalid.slice(0,2));
if(collisions.length)console.log(collisions.slice(0,3));
if(examples.length)console.log(examples);
assert(Object.values(tris).every(n=>n>0) && total.every(n=>n>0));
assert.deepEqual(missing,counts(),'Корни без опоры на высоте из flora.bin');
assert.deepEqual(onMark,counts(),'Корни на разметке');
assert.deepEqual(onRoad,counts(),'Корни на асфальте');
assert.deepEqual(onDirt,counts(),'Корни на грунтовке');
assert(trees>0 && staticCount>trees);
assert.equal(invalid.length,0,'Высота посадки стволов');
assert.equal(collisions.length,0,'Стволы пересекают асфальт, разметку или грунтовку');
