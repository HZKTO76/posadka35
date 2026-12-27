// node tools/test/unreal-wraps.mjs [папка с PosadkaData или отдельным slot.json]
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { existsSync,readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join } from 'node:path';
import { wrapView,wrapViews } from '../../js/livery.js';

const { createCanvas,loadImage } = createRequire(new URL('../unreal/package.json',import.meta.url))('@napi-rs/canvas');
const root = process.argv[2] || 'unreal/Content/PosadkaData';
const json = key => JSON.parse(readFileSync(join(root,key+'.json')));
const slot = existsSync(join(root,'runtime/world.json'))
  ? json('runtime/world').vehicles[0].custom.menu.find(s=>s.id==='wrap') : json('slot');

globalThis.document = {};
const { LIVS } = await import('../../js/tune.js');
delete globalThis.document;
assert.equal(slot.id,'wrap');
assert.equal(slot.name,'Винил');
assert.deepEqual(slot.options.map(o=>o.name),['Без винила',...LIVS.map(x=>x.n)]);
for (const name of ['Ралли Харовска','Вечер на Кубене']) assert(slot.options.some(o=>o.name===name));

const pictures = new Set();
const g = createCanvas(2048,2048).getContext('2d');
async function pixels(key,width,height) {
  const file = readFileSync(join(root,'textures',key+'.png'));
  assert.equal(file.subarray(1,4).toString(),'PNG');
  assert.equal(file[25],6,'Ожидался PNG RGBA: '+key);
  const image = await loadImage(file);
  assert.deepEqual([image.width,image.height],[width,height],key);
  g.clearRect(0,0,width,height);
  g.drawImage(image,0,0);
  const rgba = g.getImageData(0,0,width,height).data;
  const hash = createHash('sha256').update(rgba).digest('hex');
  assert(!pictures.has(hash),'Повтор изображения: '+key);
  pictures.add(hash);
  return rgba;
}

for (const [i,opt] of slot.options.entries()) {
  const layers = i ? LIVS[i-1].l : [];
  const id = String(i).padStart(2,'0');
  assert.equal(opt.price,0);
  assert(opt.brand && opt.description);
  assert.equal(opt.atlas,'t_wrap_'+id);
  assert.equal(opt.thumb,'t_wrapcard_'+id);
  assert.deepEqual(opt.view,{...wrapViews[wrapView(layers)],duration:.8});
  const card = await pixels(opt.thumb,384,288);
  for (let off=3;off<card.length;off+=4) assert.equal(card[off],255,opt.thumb);
  const rgba = await pixels(opt.atlas,2048,2048);
  const used = new Set(layers.flatMap(q=>!q.z || q.z==='S' ? ['L','R'] : [q.z]));
  const counts = {L:0,R:0,T:0,F:0,B:0};
  let straight=0,clear=0;
  for (let off=0;off<rgba.length;off+=4) {
    const a=rgba[off+3];
    if (!a) { clear++; continue; }
    // У непредумноженного цвета полупрозрачной кромки каналы могут превышать альфу.
    if (Math.max(rgba[off],rgba[off+1],rgba[off+2])>a+20) straight++;
    const y=Math.floor(off/(4*2048)),x=off/4%2048;
    counts[y<560?'L':y<1120?'R':y<1632?'T':x<1024?'F':'B']++;
  }
  for (const [zone,count] of Object.entries(counts))
    assert(used.has(zone) ? count>100 : !count,opt.name+' / '+zone);
  assert.equal(opt.panels,i ? ['R','B','L','F','T'].reduce((bits,z,j)=>bits+(counts[z]>0?1<<j:0),0) : 31);
  assert(clear>0 && (!i || straight>0),opt.atlas);
}
console.log('Винил UE',slot.options.length,'вариантов,',pictures.size,'изображений');
