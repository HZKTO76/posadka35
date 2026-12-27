// node tools/test/unreal-fleet-paint.mjs ./FleetPaint [путь к PosadkaData]
// Проверяем именно секции Paint установленных моделей, включая вставки и маски после деления рёбер.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {execFileSync} from 'node:child_process';
import {refine} from '../unreal/refine.mjs';

const [,,binary,dir='unreal/Content/PosadkaData']=process.argv;
const load=name=>readFileSync(join(dir,name));
const {vehicles}=JSON.parse(load('runtime/world.json'));
const materials=JSON.parse(load('materials.json'));
const rows=execFileSync(binary,['--factory'],{encoding:'utf8'}).trim().split(/\r?\n/);
assert.equal(vehicles.length,7);
assert.equal(rows.length,vehicles.length);

function srgb(linear){
  assert(Number.isFinite(linear) && linear>=0 && linear<=1);
  return Math.round(255*(linear<=.0031308 ? 12.92*linear : 1.055*linear**(1/2.4)-.055));
}

function checkMask(v,indices,id){
  let paint=0,inserts=0;
  const referenced=new Uint8Array(v.length/36);
  for(let at=0;at<indices.length;at+=4){
    const n=indices.readUInt32LE(at);
    assert(n<referenced.length,id);
    referenced[n]=1;
  }
  for(let at=0;at<v.length;at+=36){
    const r=v[at+32],g=v[at+33],b=v[at+34],alpha=v[at+35];
    // Окрашиваемые участки несут нейтральный оттенок линейного RGB.
    // Уплотнители и цветные детали сохраняют исходный цвет даже в секции Paint.
    assert.equal(alpha,r>=.035*255 && r===g && g===b ? 255 : 0,id);
    if(!referenced[at/36])continue;
    if(alpha===255)paint++;
    else inserts++;
  }
  assert(paint>0 && inserts>0,id);
  return {paint,inserts};
}

function inspect(name,rgb,dense){
  const bytes=load('meshes/'+name+'.p35');
  assert.equal(bytes.toString('latin1',0,4),'P35M',name);
  assert.equal(bytes.readUInt32LE(4),1,name);
  let at=12,result;
  for(let section=0;section<bytes.readUInt32LE(8);section++){
    const index=bytes.readUInt32LE(at),nv=bytes.readUInt32LE(at+4),ni=bytes.readUInt32LE(at+8);
    const row=materials[index],start=at+12,next=start+nv*36;
    at=next+ni*4;
    assert(row && nv>=3 && ni>=3 && ni%3===0 && at<=bytes.length,name);
    if(row.type!=='Paint')continue;
    assert(!result,name+' — в кузове ожидается одна секция эмали');
    const id=name+' MI_'+index;
    assert.equal(row.paintColor.length,3,id);
    const [r,g,b]=row.paintColor.map(srgb);
    assert.equal((r<<16)|(g<<8)|b,rgb,id);
    const vertices=bytes.subarray(start,next),indices=bytes.subarray(next,at);
    result=checkMask(vertices,indices,id);
    if(dense){
      const after=checkMask(...refine(vertices,indices),'SM_drive_'+id);
      assert(after.paint>=result.paint && after.inserts>=result.inserts,id);
    }
  }
  assert.equal(at,bytes.length,name);
  assert(result,name+' — нет эмали');
  return result;
}

for(const [i,car] of vehicles.entries()){
  const [type,value]=rows[i].split(' ');
  assert.equal(type,car.type);
  const rgb=Number(value);
  const {paint,inserts}=inspect(car.body,rgb,i!==0);
  if(i===0)inspect(car.custom.base,rgb,false);
  console.log(type,'#'+rgb.toString(16).padStart(6,'0'),paint,'вершин эмали,',inserts,'вставок');
}
