// Операторская часть катсцен: ключи с плавным ходом, объектив в миллиметрах, камера с рук, кадр 2.39:1, поза головы и плеч
import * as THREE from 'three';
import { V, clamp, lerp, sstep, PI } from './util.js';
import { ns, h1, MIX, Face, loadCine } from './face.js';
import { Mocap, CLIPS, loadClips } from './mocap.js';
export const AR = 2.39, BARS = a => Math.max(0, (1 - a / AR) / 2);
// ключи [время, значение…] — кубическая кривая без перелётов: скорость на пиках равна нулю, стартует и останавливается мягко
export function kf(t, K) { const n = K.length, d = K[0].length - 1, r = []; if (t <= K[0][0]) return d === 1 ? K[0][1] : K[0].slice(1); if (t >= K[n - 1][0]) return d === 1 ? K[n - 1][1] : K[n - 1].slice(1); let i = 0; while (K[i + 1][0] < t) i++; const h = K[i + 1][0] - K[i][0], u = (t - K[i][0]) / h, sl = (j, c) => (K[j + 1][c] - K[j][c]) / (K[j + 1][0] - K[j][0]), tg = (j, c) => { if (j <= 0 || j >= n - 1) return 0; const a = sl(j - 1, c), b = sl(j, c); return a * b <= 0 ? 0 : 2 * a * b / (a + b); }; for (let c = 1; c <= d; c++) { const a = K[i][c], b = K[i + 1][c], m0 = tg(i, c) * h, m1 = tg(i + 1, c) * h, u2 = u * u, u3 = u2 * u; r.push((2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * m0 + (3 * u2 - 2 * u3) * b + (u3 - u2) * m1); } return d === 1 ? r[0] : r; }
// ход, который уже начался до склейки и не закончился на ней: резать по движению
export const glide = (u, a = .25, b = .25) => { const x = lerp(a, 1 - b, clamp(u)), s = q => q * q * q * (q * (6 * q - 15) + 10), y0 = s(a), y1 = s(1 - b); return (s(x) - y0) / (y1 - y0); };
export const vfov = (mm, aspect) => 2 * Math.atan(18 / mm / aspect) * 180 / PI;
// камера с рук как чистая функция: точка p, цель look (мир), объектив mm; o: hand (0…2), seed, roll, ap (диафрагма), focus [x,y,z], blur
export function shotCam(aspect, t, p, look, mm, o = {}) {
  const h = o.hand ?? 1, s = o.seed ?? 1, q = 50 / mm, D = Math.hypot(look[0] - p[0], look[1] - p[1], look[2] - p[2]), an = (f, k) => ns(t * f, s + k) + ns(t * f * 2.7, s + k + 9) * .35; const dx = an(.55, 1) * .006 * h, dy = an(.6, 2) * .005 * h, ax = (an(.42, 3) * .0030 + ns(t * 5.1, s + 5) * .00035) * h * lerp(1, q, .5), ay = (an(.5, 4) * .0026 + ns(t * 5.7, s + 6) * .00035) * h * lerp(1, q, .5), l = Math.hypot(look[0] - p[0], look[2] - p[2]) || 1, fx = (look[0] - p[0]) / l, fz = (look[2] - p[2]) / l;
  const P = [p[0] - fz * dx, p[1] + dy, p[2] + fx * dx]; return { p: P, l: [look[0] - fz * ax * D, look[1] + ay * D, look[2] + fx * ax * D], fov: vfov(mm, aspect), roll: (o.roll || 0) + an(.35, 7) * .0022 * h, bars: BARS(aspect), dof: o.ap ?? .9, foc: o.focus ? Math.hypot(P[0] - o.focus[0], P[1] - o.focus[1], P[2] - o.focus[2]) + (o.rack || 0) : null, blur: o.blur ?? .55 };
}
// то же для заставки
export function lens(I, t, p, look, mm, o = {}) { const g = I.g, c = shotCam(g.cam.aspect, t, p, look, mm, o); I.cam(...c.p, ...c.l, c.fov); I.sh = 0; I.roll = c.roll; g.bars = c.bars; g.dof = c.dof; I.focP = null; I.focD = c.foc; g.blur = c.blur; return c; }
// свет сцены вокруг лица e: азимут от оси «лицо → камера» (плюс — слева от камеры), высота, расстояние; key/fill/rim: [азимут°, высота°, метры, сила, цвет]
export function rig(g, e, cam, o = {}) {
  const a0 = Math.atan2(cam[0] - e.x, cam[2] - e.z), at = (az, el, d) => { const a = a0 - az * PI / 180, b = el * PI / 180; return [e.x + Math.sin(a) * Math.cos(b) * d, e.y + Math.sin(b) * d, e.z + Math.cos(a) * Math.cos(b) * d]; };
  if (o.key) { const [az, el, d, i, c] = o.key, L = g.head; L.position.set(...at(az, el, d)); L.target.position.set(e.x, e.y - .1, e.z); L.target.updateMatrixWorld(); L.color.set(c || '#ffead0'); L.intensity = i * d ** 1.3 * .25; }
  if (o.rim) { const [az, el, d, i, c] = o.rim; g.cop.position.set(...at(az, el, d)); g.cop.color.set(c || '#8fb4e8'); g.cop.intensity = i * d ** 1.4 * .4; }
  if (o.fill) { const [az, el, d, i, c] = o.fill; g.fill.position.set(...at(az, el, d)); g.fill.color.set(c || '#a9b9d2'); g.fill.intensity = i * d ** 1.6 * .4; }
}
const E = new THREE.Euler(), q1 = new THREE.Quaternion(), qc = new THREE.Quaternion(), qd = new THREE.Quaternion(), AX = new THREE.Vector3(1, 0, 0);
// голова и корпус поверх позы: наклон, поворот, крен (рад); шея берёт часть, грудь — остаток
export function headPose(h, x, y, z = 0, o = {}) { // углы головы — относительно земли и разворота героя, а не наклона груди
  const A = (n, a, b, c) => h.b(n).quaternion.multiply(q1.setFromEuler(E.set(a, b, c, 'YXZ'))); if (o.chest) A('chest', o.chest[0], o.chest[1] || 0, o.chest[2] || 0);
  qc.copy(h.b('hips').quaternion).multiply(h.b('spine').quaternion).multiply(h.b('chest').quaternion).invert(); qd.setFromEuler(E.set(x, y, z, 'YXZ')); qc.multiply(qd); const N = h.b('neck').quaternion, H = h.b('head').quaternion; N.identity().slerp(qc, .46); q1.setFromAxisAngle(AX, o.neck || 0); N.multiply(q1); H.copy(N).invert().multiply(qc);
  if (o.sh) for (const q of ['L', 'R']) { const b = h.b('aU' + q); b.position.y = (h.shY ||= b.position.y) + o.sh; } }
export const eyeOf = h => { h.root.updateMatrixWorld(true); const e = h.P.h.eye[0], b = h.b('head'), r = h.mesh.skeleton.boneInverses[h.bones.indexOf(b)].elements; return V(0, e[1] + r[13], e[2] + r[14]).applyMatrix4(b.matrixWorld); };

/* ---------- актёр: тело из мокапа, голова за взглядом, лицо ---------- */
const va = V(), vb = V(), vc = V(), mi = new THREE.Matrix4();
export class Actor {
  // h — Human; o.seed — своя фаза дыхания, миганий, покачиваний
  constructor(h, o = {}) { this.h = h; h.actor = this; this.o = o; this.seed = o.seed ?? (h.look.id || 'x').split('').reduce((a, c) => a * 7 + c.charCodeAt(0), 3) % 97; this.mc = h.mc ||= new Mocap(h); this.face = null; this.T = 10 + this.seed; this.yaw = this.pitch = this.roll = 0; this.vy = this.vp = this.vr = 0; this.L = []; this.E = [[0, {}]]; this.trk = null; this.t0 = 0; this.head = .75; this.off = [0, 0, 0]; this.bl = []; this.done = new Set(); this.tense = 0; }
  // голова для крупного плана; без неё остаётся обычная
  async load(g, o = {}) { if (this.face) return this.face; const id = this.h.look.id; try { const D = await loadCine(id); this.face ||= new Face(this.h, D, { scene: g.scene, g, seed: this.seed, ...FACES[id], ...o }); this.face.show(0); } catch (e) { console.warn('cine', id, e.message); } return this.face; }
  close(on, glasses) { const f = this.face, h = this.h; if (h.accM && h.look.glasses) h.accM.visible = !on || !!glasses || !f; if (f && f.vis !== +on) f.show(+on); return f; }
  // корпус: клип мокапа, голова остаётся за актёром. fade 0 — на склейке
  body(name, o = {}) { if (!CLIPS.has(name)) { loadClips([name]).then(() => this.body(name, o)); return this; } this.mc.play(name, { mask: 'body', ...o }); return this; }
  gesture(name, o = {}) { if (CLIPS.has(name)) this.mc.play(name, { mask: 'up', ...o }); else loadClips([name]); return this; }
  // взгляд: точка, Human, Actor или функция → точка. Глаза прыгают сразу, голова идёт следом на долю head
  look(p, o = {}) { this.tg = p; this.head = o.head ?? .75; this.off = o.off || [0, 0, 0]; const q = this.point(); this.L.push([this.T, [q.x, q.y, q.z]]); if (this.L.length > 3) this.L.shift(); this.lt = this.T + (o.lag ?? .13); return this; }
  glance(p, d = .7, o = {}) { const back = this.tg, hb = this.head; this.look(p, { head: .25, ...o }); this.back = [this.T + d, back, hb]; return this; }
  point() { const p = this.tg; if (!p) { this.h.root.updateMatrixWorld(true); return va.set(0, 1.62, 6).applyMatrix4(this.h.root.matrixWorld); } if (typeof p === 'function') return va.copy(p()); if (p.isVector3) return va.copy(p); if (Array.isArray(p)) return va.set(...p); const h = p.h || p; return va.copy(eyeOf(h)); }
  emo(e, d = .45) { const c = this.cur(); this.E = [[this.T, c], [this.T + d, typeof e === 'string' ? { [e]: 1 } : e]]; return this; }
  cur() { const [a, b] = this.E; if (!b) return a[1]; const f = sstep(a[0], b[0], this.T), r = {}; for (const k in a[1]) r[k] = a[1][k] * (1 - f); for (const k in b[1]) r[k] = (r[k] || 0) + b[1][k] * f; return r; }
  // речь: [[с от начала, визема, сила]…]
  say(track, t0 = 0) { this.trk = track; this.t0 = this.T - t0; return this; }
  hush() { this.trk = null; return this; }
  blink() { this.bl.push(this.T); return this; }
  nod(k = 1) { this.nd = [this.T, k]; return this; }
  // разовые действия по времени плана: cue(t, [[.4, a => a.look(…)], …])
  cue(t, L) { L.forEach(([s, f], i) => { if (t >= s && !this.done.has(i)) { this.done.add(i); f(this); } }); return this; }
  // склейка: пружины сразу в цели
  cut() { this.done.clear(); this.L = this.L.slice(-1); this.aim(); this.yaw = this.ty; this.pitch = this.tp; this.roll = 0; this.vy = this.vp = this.vr = 0; this.E = [this.E[this.E.length - 1]]; this.trk = null; this.bl = []; this.back = null; this.nd = null; this.mc.snap?.(); return this; }
  aim() { const h = this.h; h.root.updateMatrixWorld(true); const p = vb.copy(this.point()); if (this.L.length) this.L[this.L.length - 1][1] = [p.x, p.y, p.z]; else this.L.push([this.T - 1, [p.x, p.y, p.z]]); p.applyMatrix4(mi.copy(h.root.matrixWorld).invert()); const e = h.P?.h.eye[0], hb = h.bones[0].position; vc.set(0, (e ? e[1] : 1.62) + (hb.y - .94), .08); p.sub(vc); const y = Math.atan2(p.x, p.z), x = -Math.atan2(p.y, Math.hypot(p.x, p.z)); /* глазам отведено градусов двадцать пять вбок и десять вверх, остальное доворачивает голова: иначе зрачки уходят под веки */ const hy = y * this.head, hx = x * this.head, ly = y - hy, lx = x - hx; this.ty = clamp(Math.abs(ly) > .42 ? y - Math.sign(ly) * .42 : hy, -1.05, 1.05) + this.off[1]; this.tp = clamp(lx < -.14 ? x + .14 : hx, -.5, .55) + this.off[0]; this.tr = this.off[2]; }
  // звать вместо h.update; o — то же, что у Human.update; o.keep — позу уже поставили (машина): только голова и лицо
  update(dt, o = {}) {
    const h = this.h, T = this.T += dt; if (this.back && T > this.back[0]) { const b = this.back; this.back = null; this.look(b[1], { head: b[2] }); }
    if (!o.keep) { h.update(dt, { speed: 0, ...o }); this.mc.apply(h, dt); } if (h.rag) return; this.aim();
    // голова: пружина с запаздыванием за глазами
    const w = o.w ?? 7.5, sp = (x, v, tg, k = 1) => { const W = w * k, a = W * W * (tg - x) - 1.75 * W * v; v += a * dt; return [x + v * dt, v]; }, go = T >= (this.lt || 0) ? 1 : 0; if (go) { [this.yaw, this.vy] = sp(this.yaw, this.vy, this.ty); [this.pitch, this.vp] = sp(this.pitch, this.vp, this.tp, .9); } [this.roll, this.vr] = sp(this.roll, this.vr, this.tr + clamp(this.vy * .035, -.06, .06), .7);
    const s = this.seed, e = this.cur(), em = (n, k) => (e[n] || 0) * k, br = Math.sin(T * 1.75 + s) * (1 + this.tense * .6), mo = this.trk, mt = T - this.t0; let bt = 0; if (mo) for (const [q, v, k] of mo) { const d = mt - q; if (d > -.12 && d < .22 && 'AOEUYI'.includes(v)) bt = Math.max(bt, k * Math.exp(-((d / .09) ** 2)) * (.45 + .9 * h1(Math.round(q * 50) + s))); } this.bt = lerp(this.bt || 0, bt, 1 - Math.exp(-dt * 16)); let nd = 0; if (this.nd) { const q = (T - this.nd[0]) / .62; if (q > 1) this.nd = null; else nd = Math.sin(Math.min(1, q * 1.15) * PI) ** 2 * .13 * this.nd[1]; }
    const px = this.pitch + ns(T * .7, s) * .014 + this.bt * .034 + nd + em('anger', .05) + em('sad', .10) + em('resolve', .035) + em('contempt', -.045) + em('smile', -.02) - em('surprise', .04), py = this.yaw + ns(T * .55, s + 3) * .020, pz = this.roll + ns(T * .5, s + 6) * .014 + em('contempt', .05) + em('smile', .035) * Math.sign(h1(s) - .5) - em('sad', .05);
    headPose(h, px, py, pz, { neck: .04, chest: [-.016 * br + this.bt * .010, clamp(this.yaw, -.6, .6) * .14, 0], sh: .0035 * br + this.tense * .008 });
    const f = this.face; if (f?.vis) f.perform(T, { look: this.L, emo: this.E, mouth: mo ? mo.map ? (this._m?.[0] === mo && this._m[1] === this.t0 ? this._m[2] : (this._m = [mo, this.t0, mo.map(q => [q[0] + this.t0, q[1], q[2]])])[2]) : null : null, blinks: this.bl.length ? [...this.bl] : this.o2?.noblink ? [-99] : undefined, auto: this.o2?.noblink ? 0 : 1, breath: br, lids: o.lids, add: o.add });
    if (mo && mt > mo[mo.length - 1][0] + .3) this.trk = null; if (this.bl.length && T - this.bl[0] > .5) this.bl.shift();
  }
}
// у кого что особенного: цвет глаз, волос, асимметрия, покой лица (заполняется при запекании голов)
export const FACES = {
  hero: { rest: { blink: .11, squint: .16, browDn: .06, press: .02 }, hair: { brow: { w: .036, mul: 1, l: .84, vr: .30, rt: .40, k: [.05, .03, .06, .85] }, lash: { w: .024, mul: 1, l: .56, rt: .3, max: 1e9 } } },
  vika: { rest: { blink: .16, squint: .05, browUp: .10, browOut: .10, smile: .07 }, asym: .08 }, nadya: { rest: { blink: .12, squint: .08, browUp: .08, smile: .10 }, asym: .14 }, yana: { rest: { blink: .20, squint: .08, browOut: .16, press: .05 }, asym: .12 }, dream: { rest: { blink: .22, squint: .04, browUp: .08 } },
  roma: { rest: { blink: .06, squint: .10, smile: .06 }, asym: .14 }, sasha: { rest: { blink: .10, squint: .16, browDn: .06, press: .04 } }, dyusha: { rest: { blink: .04, squint: .06, smile: .12 }, asym: .16 }, batya: { rest: { blink: .10, squint: .18, browDn: .08, frown: .08 } },
  rival: { rest: { blink: .18, squint: .16, browDn: .14, sneer: .04 }, asym: .16 }, grom: { rest: { blink: .20, squint: .20, browDn: .26, frown: .14, press: .10 } }, cop: { rest: { blink: .16, squint: .12, browDn: .10, press: .06 } },
  kasper: { rest: { squint: .05 }, asym: .12, hair: { scalp: { w: .085, mul: 2, vr: .30, rt: .30, k: [.30, .05, .10, .5] }, brow: { w: .048, mul: 2, l: .84, vr: .35, rt: .45, k: [.05, .03, .06, .85] }, lash: { w: .024, mul: 1, l: .56, rt: .3, max: 1e9 }, beard: { w: .070, mul: 1, vr: .35, rt: .30, k: [.12, .06, .10, .6] } } },
  utug: { rest: { squint: .06 }, asym: .14, hair: { scalp: { w: .095, mul: 2, vr: .34, rt: .35, k: [.30, .05, .10, .5] }, brow: { w: .048, mul: 2, l: .84, vr: .40, rt: .55, k: [.05, .03, .06, .85] }, lash: { w: .024, mul: 1, l: .56, rt: .3, max: 1e9 }, beard: { w: .013, l: .72, s: 2, vr: .2, rt: .8, k: [.10, .10, .10, .8] } } }
};
const BRW = { w: .046, mul: 3, l: .86, vr: .30, rt: .40, k: [.05, .03, .06, .85] }, LSH = { w: .036, mul: 1, l: .84, rt: .3, max: 1e9 };
for (const n of ['vika', 'nadya', 'yana', 'dream', 'roma', 'sasha', 'dyusha', 'batya', 'rival', 'grom', 'cop']) FACES[n].hair = { brow: BRW, lash: LSH };
