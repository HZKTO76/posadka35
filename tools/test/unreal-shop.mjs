// node tools/test/unreal-shop.mjs ./shop [путь к PosadkaData]
// Сравниваем одни и те же покупки в C++, автономном просмотре и игровой таблице мотора.
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {ShowroomShop} from '../unreal/shop.mjs';

globalThis.document={};
const {PERF,PM}=await import('../../js/tune.js');
delete globalThis.document;
const [program,dir='unreal/Content/PosadkaData']=process.argv.slice(2);
assert(program,'Передайте путь к собранному Tests/Shop.cpp');
const {menu,slots}=JSON.parse(readFileSync(join(dir,'runtime/world.json'))).vehicles[0].custom;
const catalog=Object.fromEntries([...menu,...slots].map(s=>[s.id,s]));
const text=execFileSync(process.execPath,['tools/test/unreal-style.mjs',program,dir,'--prices'],{encoding:'utf8'});
const used=new Set();
let kits=0,items=0,motors=0;
for(const line of text.trim().split('\n')){
  const [id,key,...fields]=line.split(' '),[mask,cost,discount,count]=fields.map(Number);
  const code=[id,key,mask].join(':');
  assert(!used.has(code),code);
  used.add(code);
  if(id==='motor'){
    const part=PERF.find(p=>p.id===key);
    assert.equal(cost,Math.round(part.b*PM[mask]/50)*50,code);
    ++motors;
    continue;
  }
  const option=catalog[id].options[key],shop=new ShowroomShop(100000,catalog);
  if(id==='kit'){
    const parts=Object.keys(option.parts).sort();
    assert(mask>=0&&mask<2**parts.length);
    for(const [i,name] of parts.entries()){
      if((mask&(1<<i))&&option.parts[name])shop.owned.add(name+'#'+option.parts[name]);
    }
    ++kits;
  }else ++items;
  const selection=id==='rims'?'rimf':id;
  const bill=shop.quote(selection,+key,option);
  assert.deepEqual([bill.cost,bill.discount,bill.parts.length],[cost,discount,count],code);
  assert(shop.pay(bill),code);
  if(cost)assert(!shop.pay(bill),code);
  const repeat=shop.quote(id==='rims'?'rimr':id,+key,option);
  assert.equal(repeat.cost,0,code);
  assert(shop.pay(repeat)&&shop.cash===100000-cost,code);
}
assert.equal(motors,PERF.length*(PM.length-1));
assert.equal(items,slots.reduce((n,s)=>n+s.options.filter(o=>o.price>0).length,0));
assert.equal(kits,catalog.kit.options.slice(1).reduce((n,o)=>n+2**Object.keys(o.parts).length,0));
const wallet=new ShowroomShop(500,catalog);
const finish=wallet.service('Покрытие',500);
assert(!wallet.pay(wallet.service('Эмаль',550)));
assert(wallet.pay(finish)&&!wallet.pay(finish)&&wallet.cash===0);
assert(!wallet.pay(wallet.service('Оклейка',-100)));
console.log('Shop parity OK:',items,'parts,',kits,'kit cases,',motors,'upgrade prices');
