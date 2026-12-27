// Летняя ветка для берёз и кустарника. Проверяем также полупрозрачные
// края, посадку внизу по центру и видимую площадь после уменьшения.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
const {createCanvas}=createRequire(new URL('../unreal/package.json',import.meta.url))('@napi-rs/canvas');
import { canopy } from '../unreal/canopy.mjs';
const src=canopy().image;
assert.equal(src.width,1024);
assert.equal(src.height,1024);
const png=src.toBuffer('image/png');
assert.deepEqual(canopy().image.toBuffer('image/png'),png);
for(let n=1024;n>=16;n>>=1){
  const ctx=createCanvas(n,n).getContext('2d');
  ctx.imageSmoothingQuality='high';
  ctx.drawImage(src,0,0,n,n);
  const buf=ctx.getImageData(0,0,n,n).data;
  let covered=0,green=0,edge=0,root=0;
  for(let i=0;i<buf.length;i+=4){
    if(buf[i+3]<77)continue;
    covered++;
    if(buf[i+1]>buf[i]+10 && buf[i+1]>buf[i+2]*1.25)green++;
    const x=i/4%n,y=Math.floor(i/4/n);
    if(x===0||x===n-1||y===0||y===n-1)edge++;
    if(Math.abs(x-n*.5)<n*.04 && y>.98*n)root++;
  }
  if(n===1024){
    assert.equal(edge,0);
    assert(root>100 && green>covered*.76);
  }
  assert(covered>n*n*.12 && covered<n*n*.53);
  console.log('Листва',n,(100*covered/n/n).toFixed(2)+'%');
}
if(process.argv[2]){
  const dir=process.argv[2];
  const rows=JSON.parse(fs.readFileSync(path.join(dir,'materials.json'))).filter(m=>m.canopy);
  assert.equal(rows.length,1);
  assert.equal(rows[0].type,'Cutout');
  assert.deepEqual(fs.readFileSync(path.join(dir,'textures',rows[0].base+'.png')),png);
}
