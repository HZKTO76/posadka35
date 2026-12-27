// Сверка вершин и обхода всех треугольников UE с исходным алгоритмом JS.
// node tools/test/unreal-refine.mjs ./Refine [путь к PosadkaData]
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {refine} from '../unreal/refine.mjs';

const [,,binary,dir='unreal/Content/PosadkaData']=process.argv;
const meshes=join(dir,'meshes');
const load=name=>readFileSync(join(meshes,name+'.p35'));
const {vehicles}=JSON.parse(readFileSync(join(dir,'runtime/world.json')));
const wheel=load('saray_steering').readUInt32LE(16);
assert.equal(vehicles.length,7);
assert.equal(wheel,9360);
function section(buffer,at){
  const id=buffer.readUInt32LE(at),n=buffer.readUInt32LE(at+4),k=buffer.readUInt32LE(at+8);
  const v=at+12,i=v+n*36,end=i+k*4;
  assert(end<=buffer.length && n>=3 && k>=3 && k%3===0);
  return {id,v:buffer.subarray(v,i),i:buffer.subarray(i,end),end};
}
let triangles=0,parts=0;
for(const {body} of vehicles.slice(1)){
  // Пишем данные только в pipe, без временного экспорта.
  const {status,stdout:actual,stderr,error}=spawnSync(binary,[meshes,'--dump',body],{maxBuffer:16*1024*1024});
  if(error)throw error;
  assert.equal(status,0,String(stderr));
  const raw=load(body),steering=actual.readUInt32LE(0);
  assert.equal(steering%3,0);
  let from=12,to=4;
  for(let j=0;j<raw.readUInt32LE(8);j++){
    const src=section(raw,from),out=section(actual,to),label=body+' MI_'+src.id;
    assert.equal(out.id,src.id,label);
    let {v,i}=src;
    if(j===1){
      assert.equal(src.id,1);
      assert((steering+wheel)*36<=v.length);
      // В секции с рулём индексы последовательно нумеруют все вершины.
      for(let k=0;k<i.length;k+=4)assert.equal(i.readUInt32LE(k),k/4);
      v=Buffer.concat([v.subarray(0,steering*36),v.subarray((steering+wheel)*36)]);
      i=i.subarray(0,i.length-wheel*4);
    }
    const [vertices,indices]=refine(v,i);
    assert(out.i.equals(indices),label+' — порядок обхода');
    assert.equal(out.v.length,vertices.length,label);
    // Только нормали могут различаться на последнее округление std::hypot.
    if(!out.v.equals(vertices))for(let k=0;k<vertices.length;k+=36){
      assert(out.v.subarray(k,k+12).equals(vertices.subarray(k,k+12)),label+' — позиция');
      assert(out.v.subarray(k+24,k+36).equals(vertices.subarray(k+24,k+36)),label+' — UV и цвет');
      for(let p=k+12;p<k+24;p+=4)assert(Math.abs(out.v.readFloatLE(p)-vertices.readFloatLE(p))<1e-6,label);
    }
    triangles+=indices.length/12;
    parts++;
    from=src.end;to=out.end;
  }
  assert.equal(from,raw.length);
  assert.equal(to,actual.length);
}
console.log('Refine: 6 кузовов,',parts,'секций,',triangles,'треугольников, UE и JS совпадают');
