// Экспортируем штатные машины в позе мастерской. Оси Three.js, метры, +X влево, +Z вперёд.
// Принимающий код переводит модели и координаты ступиц в систему Unreal одновременно.
import { Group, Vector2, Vector4 } from 'three';
import { custom, markRims } from './custom.mjs';
import { TYPES } from '../../js/car.js';
import { DET, GA } from '../../js/carmodel.js';
import { GCar } from '../../js/phys.js';
import { applyVisual, KITS, SLOTS } from '../../js/tune3d.js';
import { seatTyre } from '../../js/tyresupport.js';
import { seatBody } from '../../js/archfit.js';
import { buildWorkshop } from '../../js/workshop.js';

const corners = ['fl', 'fr', 'rl', 'rr'];
const colors = { klassik:'#71291e', klin:'#416f62', torp:'#284a7b', partner:'#909193', granit:'#1c2023', dps:'#eaeff4' };

// Стрелка и подвеска под зеркалом в игре слегка качаются от времени кадра.
// Для сравнения цельного и разборного кузова фиксируем их при выключенном моторе.
function park(car) {
  car.look(1/60);
  if (car.nd) car.nd[1].rotation.z = -GA(0);
  if (car.orn) car.orn.rotation.z = 0;
}

// Каждой машине нужен свой экземпляр. Не переставляем машину игрока и не трогаем сохранение.
function build(type, options, parts, sink) {
  const car = new GCar(type, options);
  sink.markPaint?.(car.paint);
  if (parts) {
    applyVisual(car, { parts });
    markRims(car._tn,sink);
    clearTimeout(car._warm);
  }
  park(car);
  // Повторяем Garage.align на ровном полу, без создания WebGL-контекста.
  for (const w of car.wh) seatTyre(w, car.wr, 0, new Vector2(), new Vector4());
  seatBody(car, 0);
  for (const beam of car.beams) beam.removeFromParent();
  const body = new Group();
  body.add(car.body);
  const wheels = car.wh.map((w,i) => {
    const position = w.g.position.toArray();
    w.sp.removeFromParent(); // Плоское изображение быстрого вращения.
    // Диск тормоза с суппортом не должен крутиться вместе с ободом.
    const wheel = new Group();
    wheel.add(w.m);
    body.add(w.g);
    return { wheel, position, front:i < 2, left:w.s > 0 };
  });
  return { body, wheels, radius:car.wr };
}

export async function vehicles({ G }, sink) {
  const oldDetail = DET.v;
  const save = async (name, root) => {
    root.name = name;
    root.updateMatrixWorld(true);
    await sink.model(name, root);
    return name;
  };
  const hero = { ...G.hero.o, drop:0 };
  async function stock(type, name, options) {
    const { body, wheels, radius } = build(type, options, type === 'sarai' ? {} : null, sink);
    const data = { type, name:TYPES[type].name, body:await save(name,body), radius, wheels:[] };
    for (const [i,{wheel,...anchor}] of wheels.entries()) {
      const model = await save(name + '_wheel_' + corners[i],wheel);
      data.wheels.push({model,...anchor});
    }
    return data;
  }
  try {
    DET.v = 1;
    const base = await stock('sarai','saray',hero);
    const parts = { kit:1, spoiler:3, exhaust:2, hood:1 };
    const tuned = build('sarai',hero,parts,sink);
    const kit = SLOTS.find(s => s.id === 'kit').o[parts.kit];
    const tuning = [{ name:kit.n, body:await save('saray_tuned',tuned.body), parts:{...parts,...KITS[parts.kit]} }];
    const others = [];
    for (const type of Object.keys(TYPES)) {
      if (type === 'sarai') continue;
      others.push(await stock(type,type,{ color:colors[type], rims:type === 'klassik' ? 'steel' : 'alloy', plate:'А 035 КМ 35' }));
    }
    const garage = await save('garage',buildWorkshop(false));
    const model = new GCar('sarai',hero);
    sink.markPaint?.(model.paint);
    park(model);
    return { ...base, tuning, others, custom:await custom(model,save,sink), garage, vehicleInGarage:[0,0,0], yaw:0 };
  } finally {
    DET.v = oldDetail;
  }
}
