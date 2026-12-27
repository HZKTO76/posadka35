// node tools/test/unreal-carbon.mjs [каталог PosadkaData]
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { createRequire } from 'node:module';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Mesh } from 'three';
import { Car } from '../../js/car.js';
import { DET } from '../../js/carmodel.js';
import { applyVisual } from '../../js/tune3d.js';
import { Writer } from '../unreal/mesh.mjs';

const dir=process.argv[2] || 'unreal/Content/PosadkaData';
const json=name=>JSON.parse(fs.readFileSync(join(dir,name+'.json')));
const materials=json('materials'), hero=json('runtime/world').vehicles[0];
const carbon=materials.findIndex(m=>m.type==='Carbon');
assert.deepEqual(materials.filter(m=>m.type==='Carbon'),[{
  type:'Carbon',base:'',normal:'',opacity:1,roughness:.42,metallic:.35,emission:0,
  clearCoat:1,clearCoatRoughness:.065
}]);

// Посадочные варианты перечислены в каталоге, некоторые используют одну и ту же сетку.
const variants={
  fbumper:[6],splitter:[2],fcanard:[1,2,3],hood:[1,4],mirror:[2,5],skirt:[1,3],
  spoiler:[3,4,6,8],trunk:[1],diffuser:[1,2],rcanard:[1,2,3],plateFrame:[3]
};
const expected=new Set([hero.tuning[0].body]), originals=[];
for (const [id,list] of Object.entries(variants)) {
  const slot=hero.custom.slots.find(s=>s.id===id);
  for (const index of list) {
    const {mesh,fits=[]}=slot.options[index];
    originals.push({id,index,mesh});
    expected.add(mesh);
    for (const fit of fits) expected.add(fit.mesh);
  }
}

// У города и остальных моделей читаем только заголовки, без загрузки всех вершин.
function section(root,name,id) {
  const fd=fs.openSync(join(root,'meshes',name+'.p35'),'r');
  const read=(start,n)=>{
    const b=Buffer.allocUnsafe(n);
    assert.equal(fs.readSync(fd,b,0,n,start),n,name);
    return b;
  };
  try {
    const head=read(0,12);
    assert.equal(head.toString('ascii',0,4),'P35M',name);
    assert.equal(head.readUInt32LE(4),1,name);
    let start=12, found;
    for (let i=0;i<head.readUInt32LE(8);i++) {
      const row=read(start,12), nv=row.readUInt32LE(4), ni=row.readUInt32LE(8);
      const length=nv*36+ni*4;
      if (row.readUInt32LE(0)===id) {
        assert(!found && nv>=3 && ni>=3 && ni%3===0,name);
        found={nv,ni,bytes:read(start+12,length)};
      }
      start+=12+length;
    }
    assert.equal(start,fs.fstatSync(fd).size,name);
    return found;
  } finally {
    fs.closeSync(fd);
  }
}

const found=new Set();
let vertices=0,triangles=0;
for (const name of Object.keys(json('stats'))) {
  const sec=section(dir,name,carbon);
  if (!sec) continue;
  found.add(name);
  vertices+=sec.nv;
  triangles+=sec.ni/3;
  for (let p=0;p<sec.nv*36;p+=36) {
    // #2b2d31 из tune3d.js в линейном RGBA8, без подмены цвета маской эмали.
    assert.equal(sec.bytes.readUInt32BE(p+32),0x060708ff,name);
    const u=sec.bytes.readFloatLE(p+24),v=sec.bytes.readFloatLE(p+28);
    assert(Number.isFinite(u+v) && !(u<=-12 && v<=-12),name);
  }
}
assert.deepEqual(found,expected);

// Повторно собираем только карбоновые секции оригиналов. Сверяем и UV, и геометрию
// после разбиения длинных рёбер для деформации. Номера MI у временного пакета свои.
const tmp=fs.mkdtempSync(join(tmpdir(),'p35-carbon-'));
try {
  const {createCanvas}=createRequire(new URL('../unreal/package.json',import.meta.url))('@napi-rs/canvas');
  globalThis.document={createElement:()=>createCanvas(300,150)};
  DET.v=1;
  const car=new Car('sarai',{hero:true,rims:'steel',color:'#dcdad3'},true);
  const writer=new Writer(tmp,{mats:{}});
  for (const {id,index,mesh} of originals) {
    applyVisual(car,{parts:{[id]:index}});
    clearTimeout(car._warm);
    const part=car._tn.mesh.c;
    assert(part?.visible && part.material.userData.posadkaCarbon===true,mesh);
    const key=writer.material(part.material);
    assert.deepEqual(writer.materials[key],materials[carbon],mesh);
    writer.model(mesh,new Mesh(part.geometry,part.material));
    assert(section(tmp,mesh,key).bytes.equals(section(dir,mesh,carbon).bytes),mesh);
  }
  // Равные шероховатость и металличность сами по себе не означают карбон.
  const plain=car._tn.mesh.c.material.clone();
  delete plain.userData.posadkaCarbon;
  assert.equal(writer.materials[writer.material(plain)].type,'Surface');
} finally {
  fs.rmSync(tmp,{recursive:true,force:true});
}
console.log('Carbon OK, MI_'+carbon,{variants:originals.length,models:found.size,vertices,triangles});
