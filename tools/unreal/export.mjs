// Запуск из корня. Строим настоящую игровую сцену без WebGL, но с растеризацией Canvas.
import { fileURLToPath } from 'node:url';
import path from 'node:path';
import { createCanvas, loadImage, ImageData, Image } from '@napi-rs/canvas';
import '../test/reg.mjs';
const root = fileURLToPath(new URL('../../', import.meta.url));
process.chdir(root);
Object.assign(process.env,{ SITE:root, SEED:'7', PC_HIGH:'1' });
const T = await import('three');
const read = async url => {
  const im = await loadImage(url.replace(/^tex\/s\//,'tex/'));
  const c = createCanvas(im.width, im.height);
  c.getContext('2d').drawImage(im,0,0);
  return c;
};
T.ImageLoader.prototype.loadAsync = read;
T.TextureLoader.prototype.loadAsync = async url => new T.Texture(await read(url));
Object.assign(globalThis, { Image, ImageData });
let doc;
Object.defineProperty(globalThis,'document',{ configurable:true,get:()=>doc,set:d=>{
  const build = d.createElement;
  d.createElement = tag => {
    if(tag!=='canvas')return build(tag);
    const c = createCanvas(300,150);
    c.style = {}; c.addEventListener = c.removeEventListener = ()=>{};
    return c;
  };
  doc = d;
}});
const dir = path.resolve(process.env.POSADKA_DATA || 'unreal/Content/PosadkaData');
if (process.argv.includes('--motor-only')) {
  // Машине нужны Canvas для приборов и номеров. Город и модели людей не загружаем.
  globalThis.document = {createElement:()=>({})};
  const { rebuildMotor } = await import('./motor.mjs');
  await rebuildMotor(dir);
} else {
  globalThis.makeCity = async () => {
    const { pack } = await import('./pack.mjs');
    await pack({WD,W,G:__G,g:__g},dir);
    // run.mjs завершает процесс сразу после makeCity().
    const { exportHero } = await import('./hero.mjs');
    await exportHero(dir);
  };
  process.argv.splice(2,Infinity,'await makeCity()');
  await import('../test/run.mjs');
}
