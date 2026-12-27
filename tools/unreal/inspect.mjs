// Автономный осмотр реальных сеток P35M из готового экспорта, без сервера.
// node tools/unreal/inspect.mjs /путь/осмотр.html
import fs from 'node:fs';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {fileURLToPath} from 'node:url';

const here=path.dirname(fileURLToPath(import.meta.url));
const root=path.resolve(here,'../..');
const data=path.join(root,'unreal/Content/PosadkaData');
const read=file=>fs.readFileSync(path.join(data,file));
const output=process.argv[2];
if(!output || !output.endsWith('.html')) throw Error('Укажите путь для .html');
const {vehicles:[car]}=JSON.parse(read('runtime/world.json'));
const mats=JSON.parse(read('materials.json')), textures={}, meshes={};
const {base,slots,motor}=car.custom;
const parts=[base,...(car.custom.steering?[car.custom.steering]:[]),...slots.map(s=>s.options[0].mesh).filter(Boolean)];
const hood=slots.find(s=>s.id==='hood').options[6].mesh;
const names=[...parts,hood,...motor.air,...motor.boost,...car.wheels.map(w=>w.model)];
for (const id of new Set(names)) {
  const bytes=read('meshes/'+id+'.p35');
  let off=12;
  if (bytes.toString('ascii',0,4)!=='P35M') throw Error(id);
  for (let i=0;i<bytes.readUInt32LE(8);i++) {
    const m=mats[bytes.readUInt32LE(off)];
    if (m.base && !(m.base in textures)) textures[m.base]=read('textures/'+m.base+'.png').toString('base64');
    off+=12+36*bytes.readUInt32LE(off+4)+4*bytes.readUInt32LE(off+8);
  }
  if (off!==bytes.length) throw Error(id);
  meshes[id]=bytes.toString('base64');
}
const three=file=>fs.readFileSync(path.join(root,'node_modules/three',file),'utf8');
const payload={three:three('build/three.module.min.js'),mats,meshes,textures,parts,motor,hood,wheels:car.wheels};
const packed=gzipSync(JSON.stringify(payload),{level:6});
const html=fs.readFileSync(path.join(here,'inspector.html'),'utf8')
  .replace('<!--THREE-->',()=> '<!--\n'+three('LICENSE')+'\n-->')
  .replace('@@DATA@@',packed.toString('base64'));
fs.writeFileSync(output,html);
console.log(names.length,'моделей,',Object.keys(textures).length,'карт,',Buffer.byteLength(html),'байт');
