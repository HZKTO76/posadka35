// Автономная сверка рига с позами из Tests/Hero.cpp. Без внешних запросов.
import {pilot} from './pilot.mjs';
import fs from 'node:fs';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {fileURLToPath} from 'node:url';

const root=fileURLToPath(new URL('../../',import.meta.url));
const [keys,output]=process.argv.slice(2);
if(!output?.endsWith('.html'))throw Error('hero_view.mjs motion.bin hero.html');
const data=path.join(root,'unreal/Content/PosadkaData');
const read=p=>fs.readFileSync(path.join(data,p));
const zip=buf=>gzipSync(buf,{level:5}).toString('base64');
const track=fs.readFileSync(keys);
if(track.length!==852*325*4)throw Error('Неверный размер --motion');
const payload={wheel:zip(read('meshes/saray_steering.p35')),rig:zip(read('runtime/hero.rig')),motion:zip(track),
  three:zip(fs.readFileSync(path.join(root,'node_modules/three/build/three.module.min.js'))),
  images:Object.fromEntries(['face','body','face_n','face_r','body_n'].map(k=>
    [k,read('hero/'+k+'.png').toString('base64')]))};
const template=fs.readFileSync(new URL('hero_view.html',import.meta.url),'utf8').replace('/*@@PILOT@@*/',()=>pilot.toString());
fs.writeFileSync(output,template.replace('@@LICENSE@@',()=>fs.readFileSync(path.join(root,'node_modules/three/LICENSE'),'utf8'))
  .replace('@@ASSETS@@',()=>JSON.stringify(payload)));
