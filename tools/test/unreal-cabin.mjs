// node tools/test/unreal-cabin.mjs ./Cabin [путь к PosadkaData]
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {TYPES} from '../../js/car.js';

const [,,program,root='unreal/Content/PosadkaData']=process.argv;
const read=name=>fs.readFileSync(path.join(root,name));
const {vehicles}=JSON.parse(read('runtime/world.json'));
const materials=JSON.parse(read('materials.json'));
const result=spawnSync(program,[path.join(root,'runtime')],{encoding:'utf8'});
if(result.error) throw result.error;
assert.equal(result.status,0,result.stderr);
const rows=result.stdout.trim().split(/\r?\n/);
assert.equal(rows.length,7);
assert.equal(vehicles.length,rows.length);
const near=(a,b,eps=1e-5)=>assert(Math.abs(a-b)<eps,`${a} ≠ ${b}`);

// Сверяем с самим P35M, в том числе с трёхмерным ободом руля и границами
// неокрашенных бамперов, выхлопа и балки ДПС.
for(const [index,car] of vehicles.entries()){
  const [name,...fields]=rows[index].split(' ');
  assert.equal(name,car.type);
  assert.equal(fields.length,25);
  const [dx,dy,dz,px,py,pz,ex,ey,ez,bx,by,bz,hx,hy,hz,tx,ty,tz,
    center,arm,up,length,width,head,hands]=fields.map(Number);
  const T=TYPES[name];
  near(dx,100*(T.cab[1]-.50));
  near(dy,-36);near(dz,100*(.485-.24));
  near(px,100*(T.cab[1]-.10));
  near(py,-36);near(pz,100*(T.belt-.055));
  near(ex+3,50*T.L);near(ey+2,50*T.W);
  near(center+ez,100*T.H-15);
  near(arm,125*T.L);near(up,100*T.H-22);
  const [fl,fr,rl,rr]=car.wheels.map(w=>w.position);
  near(fl[0]-rl[0],100*T.wb);near(fr[0]-rr[0],100*T.wb);
  for(const [x,y,z] of [fl,fr,rl,rr])assert(Math.abs(x)<ex && Math.abs(y)<ey && z<center);

  const mesh=read('meshes/'+car.body+'.p35');
  assert.equal(mesh.toString('ascii',0,4),'P35M');
  assert.equal(mesh.readUInt32LE(4),1);
  const lamps=Array.from({length:4},()=>({n:0,y:0,z:0}));
  let at=12,min=0,max=0,roof=0,paint=0,mirror=0,overhead=0,steering=0,cushion=0;
  const a=Math.cos(.42),b=Math.sin(.42);
  for(let section=0;section<mesh.readUInt32LE(8);section++){
    const id=mesh.readUInt32LE(at),n=mesh.readUInt32LE(at+4),indices=mesh.readUInt32LE(at+8);
    at+=12;
    for(let j=0;j<n;j++,at+=36){
      const x=mesh.readFloatLE(at),y=mesh.readFloatLE(at+4),z=mesh.readFloatLE(at+8);
      min=Math.min(min,x);max=Math.max(max,x);roof=Math.max(roof,z);
      mirror=Math.max(mirror,Math.abs(y));
      if(materials[id].type==='Paint'){
        paint=Math.max(paint,Math.abs(y));
        if(Math.abs(x-dx)<18 && Math.abs(y-dy)<11)overhead=Math.max(overhead,z);
      }
      if(id===3 || id===4){
        const light=lamps[2*(id-3)+Number(y>0)];
        light.n++;light.y+=Math.abs(y);light.z+=z;
      }
      if(id!==1)continue;
      if(Math.abs(x-dx)<22 && Math.abs(y-dy)<16 && z>36 && z<60)cushion++;
      const X=x-px,Y=y-py,Z=z-pz;
      if(Math.hypot(Math.hypot(Y,Z*a-X*b)-18.2,X*a+Z*b)<2.1)steering++;
    }
    at+=indices*4;
  }
  assert.equal(at,mesh.length);
  assert(steering>1000 && cushion>1000,`${name} — руль или сиденье не у водителя`);
  assert(hands<2.3 && overhead-head>5,`${name} — поза водителя`);
  near(hx,max+3,.051);near(tx,min-3,.051);
  for(const [i,lamp] of lamps.entries()){
    assert(lamp.n>100);
    near(lamp.y/lamp.n,i<2?hy:ty,.051);
    near(lamp.z/lamp.n,i<2?hz:tz,.051);
  }
  // Капсула у двери не задевает даже край зеркала, бокс на стоянке
  // прикрывает весь борт и свесы. При движении запас трафика считается в метрах.
  near(bx,Math.max(-min,max),1.01);near(by,paint,1.01);near(2*bz,roof,1.01);
  assert(bx+.01>=Math.max(-min,max) && by+.01>=paint && 2*bz+.01>=roof);
  assert(by+66-33>mirror && length*100>bx && width*100>by);
  console.log(name,'зазор до крыши',(overhead-head).toFixed(1),'см, хват до',
    (hands*10).toFixed(1),'мм, 4 рассеивателя');
}
