// Разбор штатного кузова и деталей мастерской. Все координаты, материалы и посадку
// получаем из игры. Для сопряжённых деталей храним только отличающиеся варианты.
import { BufferAttribute, BufferGeometry, Group, Mesh } from 'three';
import { createHash } from 'node:crypto';
import { enginePart, applyVisual, DEF, KITS, SLOTS, wheelSize } from '../../js/tune3d.js';
import { Mesher } from '../../js/carmodel.js';
import { caliperBody } from '../../js/wheelfinish.js';
import { spacerWidth } from '../../js/rimcatalog.js';
import { C } from '../../js/util.js';

const price = v => Math.round(v*.5/50)*50; // Масштаб цен в tune.js
const north = {...KITS[5],spoiler:8};
const flat = g => g.index ? g.toNonIndexed() : g;
const make = (car,cfg) => {
  applyVisual(car,cfg);
  clearTimeout(car._warm);
  return car._tn;
};

// Внутри Kit сетки без индексов. Сохраняем все атрибуты, включая швы UV и нормали.
function extract(g, runs) {
  const dest = new BufferGeometry();
  const count = runs.reduce((n,[a,b]) => n+b-a,0);
  for (const [key, attr] of Object.entries(g.attributes)) {
    const n = attr.itemSize, array = new attr.array.constructor(count*n);
    let pos = 0;
    for (const [a,b] of runs) {
      array.set(attr.array.subarray(a*n,b*n),pos);
      pos += (b-a)*n;
    }
    dest.setAttribute(key,new BufferAttribute(array,n,attr.normalized));
  }
  return dest;
}

function splitGeometry(group, g, material, owners, owner) {
  const runs = [];
  for (let i=0;i<owners.length;) {
    if (owners[i] !== owner) { i++; continue; }
    const first = i;
    while (owners[i] === owner) i++;
    runs.push([first*3,i*3]);
  }
  if (runs.length) group.add(new Mesh(extract(g,runs),material));
}

// Маски заводских деталей вычисляются один раз по треугольникам, которые исчезают
// при срезе в carmodel.js. Одинаковые треугольники учитываем с кратностью.
function faces(g, visit) {
  const p = g.attributes.position.array;
  const bytes = Buffer.from(p.buffer,p.byteOffset,p.byteLength);
  for (let i=0;i<bytes.length;i+=36) visit(bytes.toString('latin1',i,i+36),i/36);
}

function stockParts(car) {
  const state = make(car,{}), stock = {}, extras = new Group();
  const base = new Group(), keys = {
    shell:[car.shell, ['hood','fbumper','rbumper']],
    trim:[state.trim, ['headlight','taillight','fbumper','rbumper','splitter','skirt','exhaust','diffuser','spoiler','mirror','sound']],
    head:[state.head, ['headlight']], tail:[state.tail, ['taillight']], lens:[state.lens, ['headlight','taillight']]
  };
  const skip = new Set([car.wheel,...state.pl,...Object.values(keys).map(([mesh])=>mesh)]);
  for (const m of car.body.children) if (m.visible && !skip.has(m)) base.add(m.clone());
  const baseMeshes = Object.values(keys).map(([mesh,slots]) => {
    const geometry = flat(mesh.geometry);
    return {mesh,slots,geometry,owner:Array(geometry.attributes.position.count/3).fill('')};
  });
  const slots = new Set(baseMeshes.flatMap(m=>m.slots));
  for (const id of slots) {
    make(car,{parts:{[id]:1}});
    stock[id] = new Group();
    for (const part of baseMeshes.filter(p=>p.slots.includes(id))) {
      const {mesh,geometry,owner} = part, remain = new Map();
      const count = key => remain.set(key,(remain.get(key)||0)+1);
      if (mesh.visible) faces(flat(mesh.geometry),count);
      if (mesh === state.trim && state.cabin?.visible) faces(flat(state.cabin.geometry),count);
      faces(geometry,(key,i)=>{
        const left = remain.get(key);
        if (left) remain.set(key,left-1);
        else {
          if (owner[i]) throw Error('Одна штатная грань в двух деталях: '+id+' / '+owner[i]);
          owner[i] = id;
        }
      });
      splitGeometry(stock[id],geometry,mesh.material,owner,id);
      // При смене задней оптики добавляется совместимое наружное стекло.
      if (mesh === state.lens && id === 'taillight') {
        const lens = flat(mesh.geometry), extra = [];
        faces(lens,(k,i)=>{
          const left = remain.get(k);
          extra[i] = !!left;
          if (left) remain.set(k,left-1);
        });
        splitGeometry(extras,lens,mesh.material,extra,true);
      }
    }
  }
  for (const {mesh,geometry,owner} of baseMeshes) splitGeometry(base,geometry,mesh.material,owner,'');
  return {base,stock,extras};
}

// В applyVisual все части одного материала идут подряд в порядке GEO. При примерке
// одной детали между соседями появляется ровно один непрерывный блок вершин.
function inserted(previous, g) {
  if (!previous) return g;
  const a = previous.attributes.position.array, b = g.attributes.position.array;
  const n = b.length-a.length;
  if (n < 0 || n%9) throw Error('Изменилась раскладка геометрии Kit');
  if (!n) return null;
  let i = 0;
  while (i<a.length && a[i]===b[i]) i++;
  i -= i%9;
  for (let j=i;j<a.length;j++) if (a[j]!==b[j+n]) throw Error('Несовместимая примерка деталей Kit');
  return extract(g,[[i/3,(i+n)/3]]);
}

function bodyOption(car, id, index, when, stock, extras) {
  if (!index && id!=='plateBg') return stock[id] || new Group();
  const previous = {};
  if (Object.keys(when).length && id!=='plateBg') {
    const s = make(car,{parts:when});
    for (const [k,m] of Object.entries(s.mesh)) if (m.visible) previous[k] = m.geometry;
  }
  const s = make(car,{parts:{...when,[id]:index}});
  const group = id==='taillight' ? extras.clone() : new Group();
  if (id==='plateBg') {
    for (const plate of s.pl) group.add(plate.clone());
    return group;
  }
  if (id==='plateFrame') for (const sub of s.sub || []) if (sub.visible) group.add(sub.clone());
  for (const [k,m] of Object.entries(s.mesh)) {
    if (!m.visible) continue;
    const g = inserted(previous[k],m.geometry);
    if (g) group.add(new Mesh(g,m.material));
  }
  return group;
}

// Материалы эмали создаёт applyVisual отдельно для каждой оси. Крепёж и шины
// сохраняют собственные материалы даже при перекраске всего диска.
export function markRims(state,sink) {
  for (const axis of [state.rm.f,state.rm.r]) {
    sink.markRim?.(axis.f,'Face');
    sink.markRim?.(axis.l,'Lip');
  }
}

// Шина с надписями и обод крепятся независимо к одной ступице. У левых и правых
// колёс разные матрицы. Геометрию одинаковых передних и задних повторно не пишем.
async function wheels(car, s, id, save, name) {
  const rim = id==='rims';
  const models = [];
  for (let i=0;i<2;i++) {
    const hub = new Group(), w = car.wh[i], pieces = s.wx[i];
    const parent = rim ? new Group() : w.m.clone(false);
    if (rim) parent.rotation.copy(w.m.rotation);
    for (const k of rim ? ['f','l','v'] : ['g']) {
      if (pieces[k]?.parent === w.m) parent.add(pieces[k].clone());
    }
    hub.add(parent);
    models.push(await save(name+(i ? '_r' : '_l'),hub));
  }
  return [...models,...models];
}

// brakes() дописывает суппорт после ротора. Сам суппорт считаем тем же генератором
// и отделяем по его размеру. Ни ротор, ни суппорт не дублируются в базовом кузове.
async function brakes(car,id,index,mm,save,name) {
  const m = new Mesher();
  caliperBody(m,id==='caliper'?index:0,mm/2000,C(DEF.caliper.c),true);
  const count = m.out(34).attributes.position.count;
  const models = [];
  const g = flat(car.wh[0].g.children[1].geometry);
  const n = g.attributes.position.count;
  const slice = extract(g,[id==='caliper' ? [n-count,n] : [0,n-count]]);
  for (const w of car.wh.slice(0,2)) {
    const mount = new Group(), brake = w.g.children[1].clone(false);
    brake.geometry = slice;
    mount.add(brake);
    models.push(await save(name+(w.s<0?'_r':'_l'),mount));
  }
  return [...models,...models];
}

// Меняем именно посадочный диаметр. Ступица, крепёж и наружный диаметр шины
// остаются штатными, а размер тормоза ограничивает wheelSize, как в игре.
async function sizedParts(car,id,index,sizes,save,name) {
  const rotating = id==='rims'||id==='tyre';
  const baked = new Map(), bySize = [];
  for (const [i,{value,radius,mm}] of sizes.entries()) {
    const key = rotating ? radius : mm;
    if (!baked.has(key)) {
      const axle = {k:id==='rims'?index:0,d:value};
      const cfg = {rims:{f:axle,r:axle}};
      if (id!=='rims') cfg[id]={k:index};
      const state = make(car,cfg);
      const model = name+(i?'_s'+i:'');
      baked.set(key,rotating
        ? await wheels(car,state,id,save,model)
        : await brakes(car,id,index,mm,save,model));
    }
    bySize.push(baked.get(key));
  }
  return {[rotating?'wheels':'hubs']:bySize[0],bySize};
}

function contexts(id,index) {
  const list = (key,len) => Array.from({length:len},(_,i)=>({[key]:i+1}));
  if (id==='plateBg' || (index && ['fcanard','plateFrame','splitter'].includes(id))) return list('fbumper',7);
  if (id==='rcanard' && index) return list('rbumper',6);
  if (id==='skirt' && index>0 && index<4) {
    const result=[];
    for (let f=0;f<=5;f++) for(let r=0;r<=5;r++) if (f||r)
      result.push({ffender:f,rfender:r});
    return result;
  }
  if (index && (id==='diffuser'||id==='exhaust')) {
    if (id==='exhaust' && index===2) {
      const d = list('diffuser',5);
      return [...d.map(v=>({...v,rbumper:6})),{rbumper:6},...d,{rbumper:2},{rbumper:5}];
    }
    return [{rbumper:6}];
  }
  return [];
}

function digest(root) {
  const hash = createHash('sha256');
  root.updateMatrixWorld(true);
  root.traverseVisible(m=>{
    if (!m.isMesh) return;
    hash.update(JSON.stringify(m.matrixWorld.elements));
    for (const a of Object.values(m.geometry.attributes)) hash.update(a.array);
  });
  return hash.digest('hex');
}

// В браузерной мастерской при снятом капоте applyVisual уже объединяет
// отсек, наддув и фильтр. Для UE сохраняем ровно одну копию каждого узла.
export async function motorParts(car,save) {
  const base = await save('mod_hood_6',enginePart(car,'base',0));
  const motor = {boost:[],air:[]};
  for (const [id,rows] of Object.entries(motor))
    for (let level=0;level<4;level++)
      rows.push(await save('mod_'+id+'_'+level,enginePart(car,id,level)));
  return {base,motor};
}

export async function custom(car,save,sink) {
  const {base,stock,extras} = stockParts(car);
  markRims(car._tn,sink);
  // Материалы оптики исходного кузова уже записаны, их номера зависят от порядка экспорта.
  const optics = sink.material ? {head:sink.material(car.headM),tail:sink.material(car.tailM)} : undefined;
  const engine = await motorParts(car,save);
  // Штатный размер, затем три положения шкалы из WheelAdjust по кругу.
  const sizes = [DEF.rims.f.d,1,0,.5].map(value=>{
    const {inch,radius,mm} = wheelSize(car.wr,value,DEF.disc.d);
    return {name:inch.toFixed(1).replace('.',',')+'″',value,radius,mm};
  });
  const catalog = SLOTS.find(s=>s.id==='kit');
  const kits = KITS.slice(1).map((parts,i)=>({
    name:catalog.o[i+1].n,price:price(catalog.o[i+1].p),parts:i===4?north:parts
  }));
  const slots=[];
  for (const {id,n,view,o} of SLOTS) {
    if (id==='kit') continue;
    const slot = {id,name:n,view,options:[]};
    const rows = o.slice();
    if (north[id]===rows.length) rows.push(catalog.o[5]);
    for (const [index,item] of rows.entries()) {
      const name = 'mod_'+id.toLowerCase()+'_'+index;
      const option = {name:item.n,price:price(item.p)};
      slot.options.push(option);
      if (id==='hood' && index===6) {
        option.mesh = engine.base;
        continue;
      }
      if (['rims','tyre','caliper','disc'].includes(id)) {
        Object.assign(option,await sizedParts(car,id,index,sizes,save,name));
        continue;
      }
      const known=new Map(),fits=[];
      const variant = async (when, suffix) => {
        const model = bodyOption(car,id,index,when,stock,extras);
        if (!model.children.length) return '';
        const key = digest(model);
        if (!known.has(key)) known.set(key,await save(name+suffix,model));
        return known.get(key);
      };
      option.mesh = await variant({},'');
      if (index===0 && (id==='splitter'||id==='diffuser'))
        for (const i of [2,5]) fits.push({when:{[id==='splitter'?'fbumper':'rbumper']:i},mesh:''});
      for (const when of contexts(id,index)) {
        const mesh = await variant(when,'_fit'+known.size);
        if (mesh!==option.mesh) fits.push({when,mesh});
      }
      if (fits.length) option.fits = fits;
    }
    slots.push(slot);
  }
  // Проставки двигают и тормоза, и колёса. Глубокая полка смещает лишь тормоза.
  const track = ['fbumper','rbumper'].map((id,axle)=>({when:{[id]:north[id]},axle,offset:spacerWidth(5)}));
  const hubOffsets = [1,10].map(rims=>{
    const axle = { k:rims };
    make(car,{rims:{f:axle,r:axle}});
    return {when:{rims},offset:car.wh[0].g.children[1].position.x};
  });
  // Ось колонки и центр обода в исходных координатах кузова.
  const wheel=car.wheel.clone();
  const steering=await save('saray_steering',new Group().add(wheel));
  return {base:await save('saray_base',base),steering,slots,kits,track,hubOffsets,sizes,motor:engine.motor,optics};
}
