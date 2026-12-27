// node tools/test/unreal-wheelfinish.mjs — без сборки просмотрщика и повторного экспорта.
import assert from 'node:assert/strict';
import {DEF} from '../../js/tune3d.js';
import {lerp,sstep} from '../../js/util.js';
import {coatings,hex,paints} from '../../js/painteditor.js';
import {BodyMix,paintCost,rimParameters} from '../unreal/enamel.mjs';

const surface=(m,r,c)=>[m,1-r,c].map(v=>Math.round(100*v));
const wheel=q=>({tone:hex(q),surface:surface(...q.slice(3))});
const {f,r}=DEF.rims;
const bases=[{tone:'#dcdad3',surface:[15,61,100]},wheel(f.c1),wheel(f.c2),wheel(r.c1),wheel(r.c2)];
const pages=()=>bases.map(base=>new BodyMix({...base},{tone:null,surface:null}));
assert.deepEqual(bases[1],{tone:'#c5c5c5',surface:[95,83,0]});
assert.deepEqual(bases[2],{tone:'#dadada',surface:[95,90,0]});

// Каждая пара зон оплачивается один раз. Для одной задней оси тариф ниже.
for(let mask=0;mask<32;mask++){
  const all=pages();
  const price=(mask&1?500:0)+(mask&2?150:mask&8?100:0)+(mask&4?150:mask&16?100:0);
  for(const [i,page] of all.entries())if(mask&(1<<i))page.sample(6+i);
  assert.equal(paintCost(all),price,'цвет '+mask);
  for(const [i,page] of all.entries())if(mask&(1<<i))page.coat(i);
  assert.equal(paintCost(all),price,'цвет и покрытие '+mask);
  for(const [i,page] of all.entries())if(mask&(1<<i)){page.reset();page.coat(i)}
  assert.equal(paintCost(all),price,'покрытие '+mask);
  for(const page of all)page.reset();
  assert.equal(paintCost(all),0);
}

// Кузов → передняя пара → задняя пара. На шкалах целые проценты, RGB остаётся точным.
for(const [i,[,tone]] of paints.entries())for(const [j,[,m,rough,c]] of coatings.entries()){
  const all=pages(), [body,...rims]=all;
  body.sample(i);body.coat(j);
  for(let k=0;k<4;k++){
    const p=rims[k];
    p.copyFrom(k<2?body:rims[k-2]);
    assert.deepEqual(p.draft,{tone,surface:surface(m,rough,c)});
    assert.equal(hex(p.current),tone);
    assert.deepEqual(p.levels,body.levels);
  }
  assert.equal(paintCost(all),800);
  rims[0].reset();
  assert.equal(paintCost(all),750);
  assert.equal(rims[2].tone,tone);
  assert.equal(body.tone,tone);
}

// Разные исходные цвета на осях: копирование назад возвращает исходную
// привязку к материалу, даже если другая ось содержит явный RGB.
{
  const all=pages();
  const [body,front,lip]=all;
  lip.copyFrom(body);
  assert.deepEqual(lip.draft,bases[0]);
  lip.reset();
  lip.adjust(0,240);
  all[4].copyFrom(lip);
  assert.equal(paintCost(all),0);
  all[3]=new BodyMix({...bases[3],tone:'#202329'},{tone:null,surface:null});
  const rear=all[3];
  rear.copyFrom(front);
  assert.deepEqual(rear.draft,{tone:front.tone,surface:null});
  front.copyFrom(rear);
  assert(!front.dirty && paintCost(all)===100);
  rear.reset();
  front.copyFrom(rear);
  assert.equal(front.tone,'#202329');
  assert.equal(paintCost(all),150);
  const exact={tone:'#1f394e',surface:[41,69,88]};
  const source=new BodyMix(bases[0],exact);
  rear.copyFrom(source);
  assert.deepEqual(rear.draft,exact);
  const installed=new BodyMix(bases[3],rear.draft);
  installed.sample(2);installed.coat(0);installed.copyFrom(source);
  assert(!installed.dirty);
  assert.deepEqual(installed.draft,exact);
}

// Формула штатной штамповки из applyVisual в js/tune3d.js. Проверяем
// внутренние точки переходов, полное перекрытие лаком и обычные диски.
let checks=0;
for(const lip of [false,true])for(const stamped of [false,true]){
  for(const m of [0,.69,.70,.82,.95,1])for(const c of [0,.16,.34,.35,1]){
    for(let i=0;i<=100;i++){
      const matte=i/100;
      const weight=stamped?sstep(.7,.95,m)*(1-sstep(0,.35,c)):0;
      const bare=.056+.729*Math.pow(matte,lip?.67:.48);
      const want=[lerp(lerp(.05,.90,matte),bare,weight),m,c,lerp(.04,.58,sstep(.20,.97,matte))];
      const got=rimParameters(surface(m,matte,c),lip,stamped);
      assert.equal(got.length,4);
      if(!want.every((v,k)=>Math.abs(got[k]-v)<1e-12))
        assert.fail(JSON.stringify({lip,stamped,m,c,matte,got,want}));
      checks++;
    }
  }
}
console.log('Эмаль дисков', {prices:32,copies:paints.length*coatings.length*4,materials:checks});
