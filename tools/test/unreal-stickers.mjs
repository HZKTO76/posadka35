// node tools/test/unreal-stickers.mjs [каталог PosadkaData или отдельной выгрузки]
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { existsSync,readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join } from 'node:path';
import { DECALS,drawWrap } from '../../js/tune3d.js';

const { createCanvas,loadImage } = createRequire(new URL('../unreal/package.json',import.meta.url))('@napi-rs/canvas');
const root = process.argv[2] || 'unreal/Content/PosadkaData';
const json = key => JSON.parse(readFileSync(join(root,key+'.json')));
const stickers = existsSync(join(root,'runtime/world.json'))
  ? json('runtime/world').vehicles[0].custom.stickers : json('stamps');
const binary = readFileSync(join(root,'runtime/stamps.bin'));
const size=512, stride=size*size, cell=128;
assert.equal(stickers.length,110);
assert.equal(binary.length,stickers.length*stride);
assert.deepEqual(stickers.map(s=>s.id),DECALS.map(d=>d.id));
assert.equal(new Set(stickers.map(s=>s.id)).size,stickers.length);
assert.equal(stickers.filter(s=>s.lettering).length,27);

async function png(name,w,h) {
  const file = readFileSync(join(root,'textures',name+'.png'));
  assert.equal(file[24],8,name);
  assert.equal(file[25],6,name);
  const image = await loadImage(file);
  assert.deepEqual([image.width,image.height],[w,h]);
  const g = createCanvas(w,h).getContext('2d');
  g.drawImage(image,0,0);
  return g;
}
const clear = await png('t_clear',4,4);
assert(!clear.getImageData(0,0,4,4).data.some(Boolean),'t_clear должен быть прозрачным');
const atlas = await png('t_stamps',2048,1024);
const card = createCanvas(cell,cell).getContext('2d');
card.imageSmoothingQuality='high';
const decal = createCanvas(size,size).getContext('2d');
const rgba = decal.createImageData(size,size);
rgba.data.fill(255);
const masks = new Set();
const cx = createCanvas(2048,2048).getContext('2d');
let worst=0;
for (let i=0;i<16*8;i++) {
  const tile = atlas.getImageData(i%16*cell,Math.floor(i/16)*cell,cell,cell).data;
  if (i>=stickers.length) {
    assert(!tile.some(Boolean),'Заполнена резервная ячейка '+i);
    continue;
  }
  const {id,name,group,lettering,width,height}=stickers[i];
  const d=DECALS[i];
  assert.equal(name,d.n,id);
  assert.equal(group,d.g,id);
  assert.equal(lettering,d.g==='Надписи'||!!d.lettering,id);
  for (const v of [width,height]) assert(Number.isFinite(v)&&v>=.02&&v<=4.6,id);
  if (id==='kh_stage') assert.deepEqual([width,height],[4.36,.76]);
  const mask=binary.subarray(i*stride,(i+1)*stride);
  assert(mask.includes(255),id);
  if (!['sq','cross','stripe','stripe2','stripe3','kh_stripe'].includes(id))
    assert(mask.some(a=>a>0 && a<255),'Нет сглаживания '+id);
  const hash=createHash('sha256').update(mask).digest('hex');
  assert(!masks.has(hash),'Повтор маски '+id);
  masks.add(hash);
  // В проекции борта 2048x560 прямоугольник 1.1x1.28 м точно равен 512x512.
  drawWrap({S:2048,cx,tex:{}},[{d:id,z:'S',sx:1.1,sy:1.28}]);
  const left=cx.getImageData(768,24,size,size).data;
  const right=cx.getImageData(768,584,size,size).data;
  let errorL=0,errorR=0,ink=0;
  for (let j=0;j<stride;j++) {
    rgba.data[j*4+3]=mask[j];
    // У группы «Надписи» начертание зависит от шрифтов на машине экспорта.
    const a = group==='Надписи' ? left[j*4+3] : mask[j];
    const r = lettering ? j : j^(size-1);
    ink+=a;
    errorL+=Math.abs(left[j*4+3]-a);
    errorR+=Math.abs(right[r*4+3]-a);
  }
  const error = Math.max(errorL,errorR)/ink;
  assert(error<.01,'Проекция бортов '+id+' '+error);
  worst=Math.max(worst,error);
  // Миниатюра должна соответствовать именно сохранённой маске, включая текст.
  decal.putImageData(rgba,0,0);
  card.clearRect(0,0,cell,cell);
  card.drawImage(decal.canvas,2,2,cell-4,cell-4);
  const expected=card.getImageData(0,0,cell,cell).data;
  assert(tile.some(Boolean),id);
  for (let j=3;j<tile.length;j+=4) {
    assert(Math.abs(tile[j]-expected[j])<=1,'Альфа миниатюры '+id);
    if (tile[j]) assert(tile[j-1]===255&&tile[j-2]===255&&tile[j-3]===255,'Цвет миниатюры '+id);
  }
}
console.log('Наклейки UE',masks.size,'двусторонних проекций, максимальное отклонение', (worst*100).toFixed(2)+'%');
