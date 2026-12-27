// node tools/test/unreal-drive-preview.mjs путь/drive.wasm [путь к PosadkaData]
// Проверка той же сборки WASM и тех же входных массивов, что в drive_view.js.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {TYPES} from '../../js/car.js';
import {driveBridge} from '../unreal/drive_bridge.mjs';
import {sampleCity} from '../unreal/fleet_ground.mjs';

const [file='drive.wasm',data='unreal/Content/PosadkaData']=process.argv.slice(2);
const read=key=>readFileSync(join(data,'runtime',key));
const {vehicles}=JSON.parse(read('world.json'));
const {height,solid}=sampleCity(data);
const wasm=readFileSync(file),traffic=read('traffic.bin');
const grids=vehicles.map(({type},i)=>read((i?type:'saray')+'.soft'));
const load=()=>driveBridge(wasm,traffic,height,solid,vehicles,grids);

// Стойки светофора стоят отдельно от city_*. Добавляем их как в drive_assets.mjs.
const {posts}=await load();
assert.deepEqual(posts.map(p=>p[4]),[1,1,2,2]);
for(const [x,y] of posts){
  const i=Math.round(512+(x-6690)/25)+1025*Math.round(512+(y+97560)/25);
  for(const d of [0,-1,1,-1025,1025])solid[i+d]=1;
}
const {choose,drive,values:v,layout,effects,field,impact,repair,crash,opponent,panels,sparks}=await load();
assert.equal(v.length,32+16*9);
const radius=()=>Math.hypot(v[0]-66.9,v[1]+975.6);
const cars=()=>Array.from({length:9},(_,i)=>v.subarray(32+16*i,42+16*i)).filter(c=>c[0]);
const reset=i=>assert.equal(choose(i),1);
function run(steps,gas,steer=0,hand=0){
  for(let k=0;k<steps;k+=24){
    drive(Math.min(steps-k,24),gas,steer,hand);
    assert(v.every(Number.isFinite) && v[27]===0 && radius()<=105);
  }
}

const speeds=[];
for(const [i,{type}] of vehicles.entries()){
  reset(i);
  const T=TYPES[type],start=v.slice(0,32);
  assert.deepEqual([...v.slice(28,32)],[T.top,T.pw,T.m,+(T.drv==='f')],type);
  assert(layout[i].every(Number.isFinite) && layout[i][12]>0);
  assert.equal(choose(-1),0);
  assert.equal(choose(7),0);
  assert.deepEqual(v.slice(0,32),start);
  assert(v[0]===67.46 && v[1]===-953.62 && Math.abs(v[2]+3.984)<.002);
  assert.deepEqual([...v.slice(8,14)],[0,850,1,0,0,0]);
  run(120,1);
  assert(v[8]>3 && v[9]>850 && v[11]===1 && v[12]>0);
  assert(T.drv==='f' ? v[16]>v[18] : v[18]>v[16]);
  const speed=v[8],spin=v.slice(16,20);
  run(24,0,0,1);
  assert(v[8]<speed && v[16]>spin[0] && v[17]>spin[1]);
  assert.deepEqual(v.slice(18,20),spin.slice(2));
  run(192,0,0,1);
  assert(Math.abs(v[8])<.01);

  reset(i);
  run(360,1);
  const moving=v.slice(0,32);
  assert(v[8]>10 && v[10]>=2 && v[1]<start[1]-15);
  run(1,-1);
  assert(v[13]===1 && v[11]===0 && v[8]<moving[8]);
  for(let j=0;j<300 && v[10]>0;j++)run(1,-1);
  assert(v[10]===-1 && Math.abs(v[8])<.1 && !v[13]);
  const stoppedY=v[1];
  run(120,-1);
  assert(v[8]< -3 && v[1]>stoppedY+1);

  // Пакеты по 24 шага и ввод по одному шагу должны совпасть до бита.
  reset(i);
  assert.deepEqual(v.slice(0,32),start);
  for(let j=1;j<=1200;j++){
    drive(1,1,0,0);
    if(j===360)assert.deepEqual(v.slice(0,32),moving);
    if(v[27])break;
  }
  assert(v[27]===2 && radius()>104.5 && radius()<=105 && v[8]>25,type+' — граница');
  speeds.push(Math.round(v[8]*3.6));
}

// Два разных контакта. Полный выворот после трёх секунд ведёт к стене,
// небольшой доворот через две секунды выводит на встречную машину.
for(const [delay,steer,other] of [[360,-1,false],[240,-.1,true]]){
  reset(0);
  run(delay,1);
  const yaw=v[3];
  run(24,1,steer);
  assert(v[14]<v[15] && v[15]<0 && v[3]<yaw);
  let before=v[8];
  for(let i=0;i<480 && !v[27];i++){before=v[8];drive(1,1,steer,0)}
  assert(v[27]===1 && before>12);
  if(!other)assert(Math.abs(v[8])<before*.5);
  else assert(v[8]>0 && v[8]<before*.65);
  const nearest=Math.min(...cars().map(c=>Math.hypot(c[1]-v[0],c[2]-v[1])));
  assert(other ? nearest<5 : nearest>10);
  const x=512+4*(v[0]-66.9),y=512+4*(v[1]+975.6);
  let wall=false;
  for(let j=Math.floor(y)-10;j<=y+10;j++)for(let i=Math.floor(x)-10;i<=x+10;i++)
    if(Math.hypot(i-x,j-y)<=10 && solid[j*1025+i])wall=true;
  assert.equal(wall,!other);
  drive(16,0,0,0);
  assert(effects[1] && effects[2] && field.every(Number.isFinite));
  assert(crash.some(x=>Math.abs(x)>1000));
  repair();
}

// Состояние пластических деформаций возвращается вместе с машиной.
const shapes=[];
for(let i=0;i<7;i++){
  reset(i);
  assert(!effects[1] && !impact(-1) && !impact(5));
  assert.equal(impact(i%4),1);
  for(let j=0;j<3;j++)drive(24,0,0,1);
  assert(effects[1] && !effects[3] && field.every(Number.isFinite));
  assert(field.subarray(0,8192*4).some(x=>Math.abs(x)>5));
  shapes.push(field.slice(0,8192*4));
}
for(let i=6;i>=0;i--){
  reset(i);
  assert(effects[1]);
  assert.deepEqual(field.subarray(0,8192*4),shapes[i]);
  repair();
  assert(!effects[1] && effects.subarray(4).every(x=>x===0));
}
console.log('Кузова OK · 7 полей, удар о стену и встречное авто, звук, смена и ремонт');

// Атрибуты разрыва идут через тот же мост, что на кадрах ПК.
const modes=()=>[0,16,32].map(i=>panels[i]);
assert.equal(panels.length,10*13*16);
const closures=()=>[8,9,10,11,12].map(i=>panels[i*16]);
const hot=()=>sparks.subarray(0,32*8).some((x,i)=>i%8===6&&x>0);
for(let i=0;i<7;++i){
  reset(i);
  assert(impact(0));
  drive(10,0,0,1);
  assert.deepEqual(modes(),[1,2,0]);
  assert(hot() && panels[13]===1);
  drive(24,0,0,1);
  assert.deepEqual(modes(),[2,2,0]);
  assert.equal(panels[16*4],2); // Ближняя фара
  assert.equal(panels[16*5],2); // Решётка
  assert.deepEqual(closures(),[0,0,0,0,0]);
  assert(panels[14] && panels[30] && panels[14]!==panels[30]);
  const frozen=new Float32Array(field.buffer,panels[14],field.length);
  assert(frozen.every(Number.isFinite) && frozen.some(x=>x>2));
  repair();
  assert.deepEqual(modes(),[0,0,0]);
  assert(!hot());
  assert(impact(1));
  drive(24,0,0,1);drive(16,0,0,1);
  assert.deepEqual(closures(),[0,1,0,0,0]);
  assert.equal(panels[9*16+13],1); // Сорван язычок, целы обе петли
  assert(panels[9*16+4]<.96);
  repair();
  assert(impact(2));
  drive(24,0,0,1);drive(16,0,0,1);
  assert.deepEqual(closures(),[0,0,0,0,2]);
  assert.equal(panels[12*16+13],7);
  assert(panels[12*16+14] && panels[12*16+14]!==panels[2*16+14]);
  repair();
  assert(impact(4));
  drive(12,0,0,1);
  assert(hot());
  assert.deepEqual(closures(),[0,0,0,0,0]);
  assert.deepEqual(modes(),[0,0,0]);
  const scar=()=>field.subarray(8192*4,8192*8).some((x,k)=>k%4===3&&x>.1);
  assert(scar()); reset((i+1)%7); reset(i); assert(scar());
  repair(); assert(!scar());
}

// Тот же выезд на встречную полосу, что в проверке по V. Штатное управление,
// свободное торможение после контакта и две независимые решётки без постановки поз.
const slots=Array.from({length:9},(_,i)=>i);
const dent=grid=>grid.subarray(0,8192*4).reduce((max,n)=>Math.max(max,Math.abs(n)),0);
for(const [i,{type}] of vehicles.entries()){
  reset(i);
  repair();
  assert(slots.every(k=>!v[42+16*k]&&!v[43+16*k]));
  run(240,1);
  let tick=240,prior=0;
  for(;tick<520 && !v[27];tick++){
    prior=v[8];drive(1,1,-.1,0);
  }
  const k=slots.find(k=>v[42+16*k]);
  assert(k!==undefined && v[27]===1 && prior>13 && v[8]<prior*.65);
  const o=32+16*k,other=opponent(k);
  assert(v[o+11]>0 && v[o+13]>5 && other && other.field.byteOffset!==field.byteOffset);
  const pos=v.slice(o+1,o+3);
  for(let j=0;j<12;j++)drive(20,0,0,1);
  assert(v[o+10] && v[o+9] && !v[o+13] && !v[o+12] && v[o+11]>1);
  assert(Math.hypot(v[o+1]-pos[0],v[o+2]-pos[1])>1.);
  assert(other.field.every(Number.isFinite) && other.wheels.every(Number.isFinite));
  const dents=[dent(field),dent(other.field)];
  assert(dents.every(n=>n>8&&n<148));
  repair();
  assert(!effects[1] && dent(other.field)===dents[1]);
  console.log('Встречное столкновение',type,tick,dents.map(x=>x.toFixed(2)));
}

// Полный цикл 36 с. Водители проходят перекрёсток, тормозят и трогаются.
reset(0);
const phases=new Set(),models=new Set();
let moving=0,braking=0;
for(let j=0;j<185;j++){
  run(24,0,0,1);
  assert(Math.abs(v[24]-(j+1)*.2)<1e-8);
  for(let k=0;k<2;k++){
    const t=(v[24]+18*k)%36;
    assert.equal(v[25+k],t<14?4:t<17?2:t>34.6?3:1);
  }
  phases.add(v[25]);
  for(const [type,x,y,z,,,,,distance,brake] of cars()){
    assert(Number.isInteger(type) && type>=1 && type<=5 && Math.hypot(x-66.9,y+975.6)<120);
    assert(Math.abs(z)<5 && distance>=0 && (brake===0||brake===1));
    models.add(type);
    if(distance>5)moving++;
    if(brake)braking++;
  }
}
assert(moving && braking && models.size===5 && phases.size===4);
console.log('Заезд WASM', {speeds,contacts:2,traffic:models.size,phases:phases.size});
