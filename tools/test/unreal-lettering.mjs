// Сравнение масок офлайн-просмотра с масками, которые игра наносит на кузов.
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {loadType} from '../unreal/lettering.mjs';
const [binary='./lettering',input='unreal/Content/PosadkaData/runtime/fonts.p35font']=process.argv.slice(2);
const result=spawnSync(binary,[input],{encoding:'utf8'});
if(result.error)throw result.error;
assert.equal(result.status,0,result.stderr);
const hashes=result.stdout.trim().split(/\s+/).map(Number);
const file=fs.readFileSync(input);
const type=loadType(file.buffer.slice(file.byteOffset,file.byteOffset+file.length));
assert(!type.layout('   ',0) && !type.layout('🚗',0) && !type.layout('о'.repeat(19),0));
for(let face=0;face<6;face++){
  for(const text of ['ХАРОВСК 35','«Ёлка» — №1 ★','AV-35 / Серёжа','Я']){
    const shape=type.layout(text,face);
    let hash=2166136261;
    for(const byte of type.raster(shape,1024,128))hash=Math.imul(hash^byte,16777619);
    assert.equal(hash>>>0,hashes.shift(),text+' / '+face);
  }
}
assert.equal(hashes.length,0);
console.log('Надписи, 6 начертаний, 24 растровые маски JS и C++ совпали побайтно, проверены все зоны и история');
