// ПК-просмотр Энергетиков. Те же треугольники city_* и стволы, что участвуют в коллизиях UE.
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';

const size=1025, end=size-1, mid=end/2, pitch=25; // шаг в см UE
const x0=6690, y0=-97560, empty=-32768;

// Сечение грани вертикальной плоскостью. Оставляем у тонкого столба даже
// ту часть, которая попала между четырьмя соседними точками сетки.
function clip(points,axis,plane,sign){
  const out=[];
  let a=points.at(-1);
  for(const b of points){
    const x=sign*(a[axis]-plane),y=sign*(b[axis]-plane);
    if((x>=0)!==(y>=0)){
      const t=x/(x-y);
      out.push(a.map((v,i)=>v+(b[i]-v)*t));
    }
    if(y>=0)out.push(b);
    a=b;
  }
  return out;
}
const strip=(points,axis,i)=>clip(clip(points,axis,i-.5,1),axis,i+.5,-1);
const lo=v=>Math.max(0,Math.ceil(v-.5));
const hi=v=>Math.min(end,Math.floor(v+.5));

export function sampleCity(data){
  const read=key=>readFileSync(join(data,key));
  const {tiles}=JSON.parse(read('runtime/world.json'));
  const materials=JSON.parse(read('materials.json'));
  const height=new Int16Array(size*size).fill(empty),solid=new Uint8Array(height.length);
  const walls=[],paving=[];

  function floor(a,b,c,d,base){
    const xMin=Math.max(0,Math.ceil(Math.min(a[0],b[0],c[0])));
    const xMax=Math.min(end,Math.floor(Math.max(a[0],b[0],c[0])));
    const yMin=Math.max(0,Math.ceil(Math.min(a[1],b[1],c[1])));
    const yMax=Math.min(end,Math.floor(Math.max(a[1],b[1],c[1])));
    for(let y=yMin;y<=yMax;y++)for(let x=xMin;x<=xMax;x++){
      const u=((x-a[0])*(c[1]-a[1])-(y-a[1])*(c[0]-a[0]))/d;
      const v=((b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]))/d;
      if(u< -1e-8||v< -1e-8||u+v>1.00000001)continue;
      const z=Math.round(a[2]+u*(b[2]-a[2])+v*(c[2]-a[2])),i=y*size+x;
      // Вторым проходом учитываем тротуары и бордюры, но не крыши над дорогой.
      if(z>height[i]&&(!base||z<=base[i]+240))height[i]=z;
    }
  }

  for(const {mesh,center:[cx,cy,cz]} of tiles){
    if(!mesh||Math.max(Math.abs(cx-x0),Math.abs(cy-y0))>29500)continue;
    const raw=read('meshes/'+mesh+'.p35');
    if(raw.toString('ascii',0,4)!=='P35M'||raw.readUInt32LE(4)!==1)throw Error(mesh);
    let offset=12;
    for(let j=0;j<raw.readUInt32LE(8);j++){
      const row=materials[raw.readUInt32LE(offset)],nv=raw.readUInt32LE(offset+4),ni=raw.readUInt32LE(offset+8);
      offset+=12;
      const points=Array.from({length:nv},()=>{
        const p=offset;offset+=36;
        return [mid+(cx-x0+raw.readFloatLE(p))/pitch,mid+(cy-y0+raw.readFloatLE(p+4))/pitch,
                10*(cz+raw.readFloatLE(p+8))];
      });
      for(let i=0;i<ni;i+=3,offset+=12){
        const a=points[raw.readUInt32LE(offset)],b=points[raw.readUInt32LE(offset+4)],c=points[raw.readUInt32LE(offset+8)];
        if(Math.max(a[0],b[0],c[0])<-.5||Math.min(a[0],b[0],c[0])>end+.5||
           Math.max(a[1],b[1],c[1])<-.5||Math.min(a[1],b[1],c[1])>end+.5)continue;
        const d=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
        if(row.ground||row.roadSurface){
          if(d<0)floor(a,b,c,d);
          continue;
        }
        // Обход UE. Опора допускается при нормали вверх с Z >= 0,6.
        const nx=(b[1]-a[1])*(c[2]-a[2])-(c[1]-a[1])*(b[2]-a[2]);
        const ny=(b[2]-a[2])*(c[0]-a[0])-(c[2]-a[2])*(b[0]-a[0]);
        if(d<0 && nx*nx+ny*ny<=(d*pitch*10*4/3)**2)paving.push([a,b,c,d]);
        else if(Math.max(a[2],b[2],c[2])-Math.min(a[2],b[2],c[2])>=120)walls.push([a,b,c]);
      }
    }
    if(offset!==raw.length)throw Error('Некорректные секции '+mesh);
  }

  const base=height.slice();
  for(const [a,b,c,d] of paving)floor(a,b,c,d,base);
  if(height.includes(empty))throw Error('Нет рельефа в ячейке '+height.indexOf(empty));
  for(const points of walls){
    const left=lo(Math.min(...points.map(p=>p[0]))),right=hi(Math.max(...points.map(p=>p[0])));
    for(let x=left;x<=right;x++){
      const column=strip(points,0,x);
      const start=lo(Math.min(...column.map(p=>p[1]))),stop=hi(Math.max(...column.map(p=>p[1])));
      for(let y=start;y<=stop;y++){
        const i=y*size+x;
        if(solid[i])continue;
        const z=strip(column,1,y).map(p=>p[2]-height[i]);
        if(Math.max(...z)>=240 && Math.min(...z)<=1300)solid[i]=1;
      }
    }
  }
  // Капсулы из PosadkaBakeCommandlet, радиус 22 см до масштаба экземпляра.
  for(const tile of tiles)for(const {instances,trunk} of tile.foliage)if(trunk){
    for(const [cx,cy,,,scale] of instances){
      const u=mid+(cx-x0)/pitch,v=mid+(cy-y0)/pitch,r=22*scale/pitch;
      for(let y=lo(v-r);y<=hi(v+r);y++)for(let x=lo(u-r);x<=hi(u+r);x++){
        if(Math.max(0,Math.abs(u-x)-.5)**2+Math.max(0,Math.abs(v-y)-.5)**2<=r*r)solid[y*size+x]=1;
      }
    }
  }
  return {height,solid};
}

// node tools/unreal/fleet_ground.mjs [путь к PosadkaData]
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
  const {height,solid}=sampleCity(process.argv[2]||'unreal/Content/PosadkaData');
  const at=(x,y)=>Math.round(512+4*y)*1025+Math.round(512+4*x);
  assert.equal(height.length,1025**2);
  assert.equal(solid.length,height.length);
  // Пересечения луча с асфальтом city_19: центр, западнее и южнее по осям UE.
  assert.deepEqual([height[at(0,0)],height[at(-5,0)],height[at(0,5)]],[-3848,-3903,-3898]);
  assert(solid[at(23.25,-13)] && solid[at(19.25,11)]);
  // Свободный коридор шириной 2,5 м на четырёх выездах из перекрёстка.
  for(const [dx,dy] of [[-13,218.2],[12.2,-317.8],[-230.8,-9.4],[148.7,8.9]]){
    const length=Math.hypot(dx,dy),u=dx/length,v=dy/length;
    for(let side=-1.25;side<=1.25;side+=.125){
      let last;
      for(let d=0;d<=125;d+=.125){
        const i=at(u*d-v*side,v*d+u*side);
        assert(!solid[i] && (last===undefined || Math.abs(height[i]-last)<100),'Проезд '+i);
        last=height[i];
      }
    }
  }
  console.log('Энергетиков, 4 проезда по 125 м', {center:height[at(0,0)],solid:solid.reduce((a,b)=>a+b)});
}
