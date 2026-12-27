// Проверка всех вариантов мастерской в готовом экспорте. Запускается из unreal-pack.mjs.
import assert from 'node:assert/strict';
import { SLOTS, KITS, DEF, wheelSize } from '../../js/tune3d.js';
import { spacerWidth } from '../../js/rimcatalog.js';
import { catalogView, wheelViews } from '../unreal/views.mjs';

const unit = n => Number.isFinite(n) && n >= 0 && n <= 1;
const price = p => Math.round(p / 100) * 50;
const text = s => typeof s === 'string' && s.trim() && !/undefined|\[object Object\]/.test(s);
// Для этих вариантов снятая деталь или заводская поверхность уже учтена базовым кузовом.
const empty = new Set(['ffender:0','rfender:0','fcanard:0','rcanard:0','trunk:0','plateFrame:0',
  'skirt:5','splitter:5','diffuser:5','sound:5','spoiler:7']);

function checkOption(o,key) {
  for (const field of ['name','brand','description']) assert(text(o[field]),key+' '+field);
  assert(Number.isSafeInteger(o.price) && o.price >= 0 && o.price % 50 === 0,key+' price');
  const {yaw,pitch,dist,t,duration} = o.view;
  assert(Array.isArray(t) && t.length === 3 && [yaw,pitch,dist,...t,duration].every(Number.isFinite),key);
  assert(Math.abs(yaw) <= Math.PI && pitch >= -.15 && pitch <= 1.25 && dist >= .42 && dist <= 9,key);
  assert(duration === 0 || (duration >= .3 && duration <= 1.5),key+' duration');
}

function checkWheels(car,materials,mesh) {
  const {sizes,slots,wheelMenu} = car.custom;
  assert.deepEqual(sizes.map(s=>s.value),[DEF.rims.f.d,1,0,.5]);
  for (const s of sizes) {
    const {inch,radius,mm} = wheelSize(car.radius / 100,s.value,DEF.disc.d);
    assert.equal(s.name,inch.toFixed(1).replace('.',',')+'″');
    assert.equal(s.radius,radius,s.name);
    assert.equal(s.mm,mm,s.name);
  }
  assert.deepEqual(wheelMenu.map(s=>s.id).sort(),['rimFace','rimLip','rimSize']);
  for (const {id,name,options,axles} of wheelMenu) {
    assert(text(name) && options.length > 1,id);
    assert.deepEqual(axles,wheelViews(id),id);
    if (id === 'rimSize') assert.equal(options.length,sizes.length);
    for (const [i,opt] of options.entries()) {
      const key = id+':'+i;
      checkOption(opt,key);
      assert.equal(opt.price,0,key);
      assert.deepEqual(opt.view,axles[0],key);
      if (id === 'rimSize') assert.equal(opt.name,sizes[i].name,key);
      else assert.match(opt.color,/^[a-f\d]{6}$/i,key);
    }
  }
  for (const type of ['RimFace','RimLip']) assert(materials.some(m=>m.type === type),type);
  for (const id of ['rims','tyre','disc','caliper']) {
    const slot = slots.find(s=>s.id === id);
    assert.deepEqual(slot.axles,wheelViews(id),id);
    const hub = id === 'disc' || id === 'caliper';
    for (const [i,opt] of slot.options.entries()) {
      const key = id+':'+i;
      assert.equal(opt.bySize.length,sizes.length,key);
      assert.deepEqual(opt.bySize[0],hub ? opt.hubs : opt.wheels,key);
      for (const [j,models] of opt.bySize.entries()) {
        // Одинаковый диаметр ротора даёт общий комплект тормозов для нескольких ободов.
        const source = hub ? sizes.findIndex(s=>s.mm === sizes[j].mm) : j;
        const model = 'mod_'+id+'_'+i+(source ? '_s'+source : '');
        assert.deepEqual(models,['_l','_r','_l','_r'].map(s=>model+s),key+' '+sizes[j].name);
        models.forEach(mesh);
      }
    }
  }
}

export function checkCatalog(data,materials,stats,reference) {
  const {base,slots,menu,kits,track,hubOffsets,sizes,motor} = data.vehicles[0].custom;
  const byId = new Map(slots.map(s => [s.id,s]));
  assert.equal(slots.length,23);
  assert.equal(byId.size,slots.length);
  const mesh = name => {
    assert(text(name) && Object.hasOwn(stats,name) && stats[name].triangles > 0,'Нет модели '+name);
    reference.add(name);
  };
  mesh(base);
  assert.equal(data.vehicles[0].custom.steering,'saray_steering');
  mesh(data.vehicles[0].custom.steering);
  assert.equal(base,'saray_base');
  assert.deepEqual(Object.keys(motor).sort(),['air','boost']);
  for (const [id,levels] of Object.entries(motor)) {
    assert.deepEqual(levels,[0,1,2,3].map(i=>'mod_'+id+'_'+i));
    levels.forEach(mesh);
  }
  checkWheels(data.vehicles[0],materials,mesh);
  const parts = (when,key) => {
    assert(Object.keys(when).length > 0,key);
    for (const [id,i] of Object.entries(when))
      assert(Number.isInteger(i) && i >= 0 && i < byId.get(id)?.options.length,key+' '+id+':'+i);
  };

  const kit = SLOTS.find(s => s.id === 'kit');
  const north = {...KITS[5],spoiler:8};
  let options = 0, fits = 0;
  for (const {id,n,o,view} of SLOTS) {
    if (id === 'kit') continue;
    const slot = byId.get(id);
    assert.equal(slot.name,n,id);
    assert.deepEqual(slot.view,view,id);
    const rows = north[id] === o.length ? [...o,kit.o[5]] : o;
    assert.equal(slot.options.length,rows.length,id);
    for (const [i,opt] of slot.options.entries()) {
      const key = id+':'+i, model = 'mod_'+id.toLowerCase()+'_'+i;
      options++;
      checkOption(opt,key);
      assert.equal(opt.name,rows[i].n,key);
      assert.equal(opt.price,price(rows[i].p),key);
      assert.deepEqual(opt.view,catalogView(id,i,view),key);
      const mount = ['rims','tyre'].includes(id) ? 'wheels' : ['caliper','disc'].includes(id) ? 'hubs' : 'mesh';
      assert.deepEqual(['wheels','hubs','mesh'].filter(k=>k in opt),[mount],key);
      if (mount !== 'mesh') {
        assert(!opt.fits,key);
        continue;
      }
      assert.equal(opt.mesh,empty.has(key) ? '' : model,key);
      if (opt.mesh) mesh(opt.mesh);
      const seen = [];
      for (const fit of opt.fits ?? []) {
        fits++;
        parts(fit.when,key);
        assert(!(id in fit.when),key);
        // Срабатывает первое совпадение. Общее правило не должно закрывать частный случай.
        assert(!seen.some(rule=>Object.entries(rule).every(([k,v])=>fit.when[k] === v)),key);
        seen.push(fit.when);
        if (!i && (id === 'splitter' || id === 'diffuser')) {
          const part = id === 'splitter' ? 'fbumper' : 'rbumper';
          assert([2,5].includes(fit.when[part]) && fit.mesh === '',key);
        } else {
          assert(fit.mesh.startsWith(model+'_fit'),key);
          mesh(fit.mesh);
        }
      }
    }
  }
  assert.equal(options,161);
  assert.equal(fits,251);
  assert.deepEqual(menu.map(s=>[s.id,s.options.length]),[['kit',6],['color',15],['finish',4],['wrap',11]]);
  for (const s of menu) {
    assert(text(s.name));
    for (const [i,opt] of s.options.entries()) {
      checkOption(opt,s.id+':'+i);
      if (s.id !== 'kit' || !i) assert.equal(opt.price,0);
      if (s.id === 'wrap') {
        const index=String(i).padStart(2,'0');
        assert.equal(opt.atlas,'t_wrap_'+index);
        assert.equal(opt.thumb,'t_wrapcard_'+index);
      }
      if (s.id === 'color') assert.match(opt.color,/^[a-f\d]{6}$/i);
      if (s.id === 'finish') assert(i ? opt.finish.length === 5 && opt.finish.every(unit) : opt.finish === null);
    }
  }
  assert.deepEqual(menu[0].options[0].parts,{});
  assert.equal(kits.length,5);
  for (const [i,k] of kits.entries()) {
    parts(k.parts,k.name);
    assert.deepEqual(k.parts,i === 4 ? north : KITS[i+1]);
    const {name,price:cost,parts:items} = menu[0].options[i+1];
    assert.deepEqual(k,{name,price:cost,parts:items});
    assert.equal(name,kit.o[i+1].n);
    assert.equal(cost,price(kit.o[i+1].p));
  }
  for (const entry of [...track,...hubOffsets]) parts(entry.when,'Смещение');
  assert.deepEqual(track,['fbumper','rbumper'].map((id,axle)=>({axle,when:{[id]:north[id]},offset:spacerWidth(5)})));
  assert.deepEqual(hubOffsets,[{when:{rims:1},offset:-.016},{when:{rims:10},offset:-.031}]);
  const paints = materials.filter(m=>m.type === 'Paint');
  assert(paints.length);
  for (const m of paints) assert(m.paintColor.length === 3 && [...m.paintColor,m.roughness,m.metallic,
    m.clearCoat,m.clearCoatRoughness,m.flakeStrength].every(unit),'Материал кузова');
  console.log({slots:slots.length,options,fits,kits:kits.length,colors:menu[1].options.length,
    finishes:menu[2].options.length,sizes:sizes.length});
}
