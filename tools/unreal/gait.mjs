// Ключи Human.update в исходных осях. Пишем локальные вращения, чтобы при
// смешивании клипов в UE не менялась длина плеча, предплечья или голени.
import {Euler, Quaternion, Vector3} from 'three';

const bones = 25, seconds = 16, idle = seconds*20, stride = 96, steering = 33;
const states = [null, -1/.12, 0, 1/.12]; // земля, падение, вершина прыжка, подъём
const smooth = x => x*x*(3-2*x);
const halfTurn = new Quaternion(0,1,0,0), undoTurn = halfTurn.clone().invert();

// Когда голень на бегу или бедро в кресле проходит вдоль полюса ИК,
// aimQ в Human может развернуть поперечные оси на 180°. Возвращаем их
// в плоскость сгиба колена. Следующий сустав и стопа остаются на месте.
function alignKnees(rot) {
  for (const thigh of [13,17]) {
    const world = rot[0].clone();
    for (const i of [thigh,thigh+1]) {
      world.multiply(rot[i]);
      if (1-2*(world.y*world.y+world.z*world.z)<0) {
        world.multiply(halfTurn);
        rot[i].multiply(halfTurn);
        rot[i+1].premultiply(undoTurn);
      }
    }
  }
}

function drive(h, right) {
  // js/car.js и js/anim.js. Центр руля относительно корня сидящего водителя.
  // Рука сохраняет хват при малых углах и скользит по ободу у границы досягаемости.
  const turn = -.68*Math.tanh(3*right)/Math.tanh(3);
  const wheel = new Quaternion().setFromEuler(new Euler(.42, Math.PI, turn, 'YXZ'));
  h.carc = {st:-right, road:-right*.28, pedal:0, foot:0, brake:0};
  for (const side of [1,-1]) {
    const f = side>0 ? Math.PI-.325 : .325;
    const p = new Vector3(.233*Math.cos(f),.233*Math.sin(f),.091)
      .applyQuaternion(wheel).add(new Vector3(0,.65,.40));
    const wrist = wheel.clone()
      .multiply(new Quaternion().setFromEuler(new Euler(Math.PI/2,0,f+(side<0 ? Math.PI : 0),'ZXY')))
      .multiply(new Quaternion().setFromEuler(new Euler(.10,-.04*side,-.176*side)));
    h[side>0 ? 'handL' : 'handR'] = {p, wrist, loc:true, grip:1, release:0};
  }
}

export function gait(human) {
  if (!human.P || human.bones.length!==bones) throw new Error('Для походки нужен загруженный герой PPL');
  // У исходного экземпляра остаётся нейтральная поза для экспорта меша и лица.
  const h = new human.constructor(human.look);
  const frames = states.length*(idle+stride*2)+steering;
  const result = Buffer.alloc(32 + bones*16 + frames*(3+bones*4)*4);
  result.write('P35G');
  let at = 4;
  const put = x => {
    if (!Number.isFinite(x)) throw new Error('Недопустимая поза Human');
    at = result.writeFloatLE(x,at);
  };
  for (const n of [1,bones,idle,stride,steering,seconds,states.length]) at = result.writeUInt32LE(n,at);
  h.bones.forEach((bone,i) => {
    const parent = h.bones.indexOf(bone.parent);
    if (i && (parent<0 || parent>=i)) throw new Error('Неверный порядок костей Human');
    at = result.writeInt32LE(parent,at);
    const m = h.mesh.skeleton.boneInverses[i].elements;
    for (const j of [12,13,14]) put(-m[j]);
  });
  h.style = 1;
  function pose(t,phase,speed,vy) {
    h.t = t;
    h.ph = phase;
    h.sp = speed;
    h.vy = vy ?? 0;
    h.air = Number(vy!==null);
    h.update(0,{speed,ground:false,air:vy!==null,fid:0});
    const rot = h.bones.map(b=>b.quaternion.clone().normalize());
    alignKnees(rot);
    return {root:h.bones[0].position.clone(), rot};
  }
  function save(p) {
    p.root.toArray().forEach(put);
    for (const q of p.rot) q.toArray().forEach(put);
  }
  for (const vy of states) {
    for (let i=0; i<idle; ++i) {
      const t = seconds*i/idle, p = pose(t,0,0,vy);
      // Дыхание и взгляд не имеют общего периода. Сводим последние две
      // секунды с движением, которое непосредственно предшествует началу.
      if (t>seconds-2) {
        const prior = pose(t-seconds,0,0,vy), amount = smooth((t-seconds+2)/2);
        p.root.lerp(prior.root,amount);
        p.rot.forEach((q,j)=>q.slerp(prior.rot[j],amount));
      }
      save(p);
    }
    for (const speed of [2,5.5])
      for (let i=0; i<stride; ++i) save(pose(0,i/stride,speed,vy));
  }
  h.setLoop('drive');
  h.lwF = 1;
  for (let i=0; i<steering; ++i) {
    drive(h,2*i/(steering-1)-1);
    save(pose(0,0,0,null));
  }
  h.own?.dispose();
  h.dispose();
  if (at!==result.length) throw new Error('Размер hero.gait');
  return result;
}
