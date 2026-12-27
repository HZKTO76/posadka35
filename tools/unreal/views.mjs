// Берём планы из того же Showroom.detail, что и браузер. Выход в метрах и радианах Three.js.
import { Showroom, overview } from '../../js/showroom.js';
import { TYPES } from '../../js/car.js';
import { hull } from '../../js/carmodel.js';
import { wheelView } from '../../js/wheelview.js';

// Штатные ступицы «Сарая» из Car до проставок. Для wheelView достаточно одной на ось.
const body = hull(TYPES.sarai);
function hub(z) {
  const x = TYPES.sarai.W / 2 * body.taper(z) - .200 / 2 - .028;
  return { z, g:{ position:{ x } } };
}
const hero = { wr:body.wr, wh:[hub(body.za[0]), null, hub(body.za[1])] };
const wheels = new Set(['rimf','rimr','rims','tyre','disc','caliper','wsize']);
const paint = new Set(['prim1','prim2','pr1','pr2','pcal','tint','plate','pbody']);

// Две оси, исходная колея. При установке проставок к t[0] прибавляется вылет выбранной оси.
export function wheelViews(id) {
  if (!['rims','tyre','disc','caliper','rimFace','rimLip','rimSize'].includes(id))
    throw new RangeError('Неизвестный узел колеса '+id);
  const t = {
    G:{hero}, c:{parts:{}}, cam:overview,
    menu:{state:'edit',rimCloseup:id.startsWith('rim')},
    x:{id:id === 'rimSize' ? 'wsize' : id}
  };
  return [false,true].map(rear => {
    const {yaw,pitch,dist,t:target,duration} = wheelView(t,rear,-1,id === 'tyre' ? 'part' : 'rim');
    return {yaw,pitch,dist,t:target,duration};
  });
}

export function catalogView(id, optionIndex, defaultView, side = -1) {
  const x = { id, view:defaultView, t:'opt' };
  const sec = wheels.has(id) ? 'wheel' : paint.has(id) ? 'paint' : 'body';
  // Только выбор ракурса, без создания DOM и запуска движения камеры.
  // Не меняем знак t[0] при смене борта, PosadkaOrbit отражает его непрерывно по yaw.
  let view;
  const menu = Object.assign(Object.create(Showroom.prototype), {
    side, title:{}, count:{}, stage(state) { this.state = state; },
    rearWheel:sec === 'wheel' && defaultView?.t?.[2] < 0
  });
  menu.t = {
    x, sec, menu, G:{ hero }, c:{ parts:{ [id]:optionIndex } }, cam:overview,
    ft:{ style:{ removeProperty() {} } }, el:{ classList:{ toggle() {} }, dataset:{} },
    look({ yaw, pitch, dist, t, duration }, sweep) {
      // Подлёты с боковым смещением карточки занимают 0,85 с. Ноль — расчёт по длине дуги.
      view = { yaw, pitch, dist, t:[...t], duration:duration ?? (sweep ? .85 : 0) };
    }
  };
  menu.detail(x);
  return view;
}
