// c++ -std=c++20 -O2 unreal/Tests/Lacquer.cpp -o Lacquer
// node tools/test/unreal-lacquer.mjs ./Lacquer
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {paints,coatings,hsv,hex} from '../../js/painteditor.js';
import {enamelParameters,pearlStrength,BodyMix} from '../unreal/enamel.mjs';

const program=process.argv[2] || './Lacquer';
const rows=flag=>execFileSync(program,[flag],{encoding:'utf8'}).trimEnd().split(/\r?\n/).map(line=>line.split('\t'));
const rgb=color=>parseInt(color.slice(1),16);
const palette=rows('--palette');
assert.equal(paints.length,36);
assert.equal(coatings.length,6);
assert.equal(palette.length,paints.length+coatings.length);
for (const [name,color] of paints) {
  const [h,s,v]=hsv(color);
  const expected=[name,rgb(color),Math.round(h*360),Math.round(s*100),Math.round(v*100)];
  assert.deepEqual(palette.shift(),expected.map(String),name);
}
for (const [name,metal,matte,clear] of coatings) {
  const surface=[metal,1-matte,clear].map(v=>Math.round(100*v));
  const line=palette.shift();
  assert.deepEqual(line.slice(0,4),[name,...surface.map(String)],name);
  const parameters=enamelParameters(surface);
  assert.equal(pearlStrength(surface),name==='Перламутр'?1:0);
  assert.equal(parameters.length,5);
  assert.equal(line.length,9);
  for (const [i,value] of parameters.entries())
    assert(Math.abs(Number(line[i+4])-value)<1e-12,name+' — параметр '+i);
}

const samples=rows('--hsv');
const mix=new BodyMix({tone:'#dcdad3',surface:[15,61,100]},{tone:null,surface:null});
assert(!mix.dirty && !pearlStrength(mix.draft.surface));
mix.sample(8);mix.coat(2);
assert(mix.dirty && mix.tone==='#a01432' && pearlStrength(mix.draft.surface)===1);
mix.adjust(3,56);
assert.equal(pearlStrength(mix.draft.surface),.5);
mix.adjust(5,0);
assert.equal(pearlStrength(mix.draft.surface),0);
mix.reset();
assert(!mix.dirty && mix.tone==='#dcdad3');
assert.equal(samples.length,12000);
for (const line of samples) {
  const [h,s,v,actual]=line.map(Number);
  assert.equal(line.length,4);
  assert(h>=0 && h<=360 && s>=0 && s<=100 && v>=0 && v<=100);
  assert.equal(actual,rgb(hex([h/360,s/100,v/100])),line.join(' '));
}
console.log('Эмаль UE и браузера совпадает', {colors:paints.length,coatings:coatings.length,hsv:samples.length});
