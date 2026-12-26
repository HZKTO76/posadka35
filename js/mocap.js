// Мокап (CMU Graphics Lab, см. anim/LICENSE.txt): загрузка клипов и проигрыватель для Human.
// Порядок в кадре:  h.update(dt, {speed: 0});  mc.apply(h, dt);
// В кадре ничего не выделяется: вся математика на заранее созданных массивах.
import { surf } from './world.js';
export const CLIPS = new Map();
const NJ = 19, FPS = 30;
// суставы клипа → кости Human
const BI = [0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 13, 14, 15, 16, 17, 18, 19, 20], J = { hips: 0, spine: 1, chest: 2, neck: 3, head: 4, aUL: 5, aLL: 6, hL: 7, aUR: 8, aLR: 9, hR: 10, lUL: 11, lLL: 12, ftL: 13, toL: 14, lUR: 15, lLR: 16, ftR: 17, toR: 18 };
export const JB = BI;
const MIR = [0, 1, 2, 3, 4, 8, 9, 10, 5, 6, 7, 15, 16, 17, 18, 11, 12, 13, 14];
const LTH = .44, LSH = .42, LUA = .29, LFA = .255, ANK = .08, HW = .095, BALL = .12, HEEL = -.065, BH = .035;
const cl = (v, a, b) => v < a ? a : v > b ? b : v, PI = Math.PI, wrap = a => { a %= PI * 2; return a > PI ? a - PI * 2 : a < -PI ? a + PI * 2 : a; };

/* ---------- загрузка и распаковка ---------- */
const AB = (() => { let s = ''; for (let i = 35; i < 127; i++) { const c = String.fromCharCode(i); if (c !== '\\' && c !== '<' && c !== '&') s += c; } return s; })(), IA = new Uint8Array(128); for (let i = 0; i < AB.length; i++) IA[AB.charCodeAt(i)] = i;
function dec(s, n, out, o, st, k) { // поток целых: 1-я цифра — порядок разности, знак −39…39 или тройка
  const two = s[0] === '2'; let p = 1, v = 0, d = 0; for (let i = 0; i < n; i++) { let x = IA[s.charCodeAt(p++)]; if (x > 78) { x = (x - 79) * 6241 + IA[s.charCodeAt(p++)] * 79; x += IA[s.charCodeAt(p++)] - 24964; } else x -= 39; if (!i) v = x; else { d = two && i > 1 ? d + x : x; v += d; } out[o + i * st] = v / k; }
}
const unrle = (a, n) => { const o = new Uint8Array(n); let p = 0; for (let i = 0; i < a.length; i += 2) for (let j = 0; j < a[i + 1]; j++) o[p++] = a[i]; return o; };
export function parseClip(R) {
  const n = R.n, q = new Float32Array(n * NJ * 4), hip = new Float32Array(n * 3), root = new Float32Array(n * 3), t3 = new Float32Array(n * 3), sg = new Float32Array(NJ).fill(1);
  R.q.forEach((e, j) => { const ix = unrle(e[0], n); for (let c = 0; c < 3; c++) dec(e[c + 1], n, t3, c, 3, 2047); for (let i = 0; i < n; i++) { const o = (i * NJ + j) * 4, m = ix[i]; let s = 0, k = 0; for (let c = 0; c < 4; c++) if (c !== m) { const v = t3[i * 3 + k++]; q[o + c] = v; s += v * v; } q[o + m] = Math.sqrt(Math.max(0, 1 - s)); if (i) { const p = o - NJ * 4; if (q[o] * q[p] + q[o + 1] * q[p + 1] + q[o + 2] * q[p + 2] + q[o + 3] * q[p + 3] < 0) for (let c = 0; c < 4; c++) q[o + c] = -q[o + c]; } } const a = j * 4, b = ((n - 1) * NJ + j) * 4; if (q[a] * q[b] + q[a + 1] * q[b + 1] + q[a + 2] * q[b + 2] + q[a + 3] * q[b + 3] < 0) sg[j] = -1; });
  for (let c = 0; c < 3; c++) { dec(R.h[c], n, hip, c, 3, 8000); dec(R.r[c], n, root, c, 3, c < 2 ? 8000 : 4000); }
  const L = !!R.loop, k = L ? n / (n - 1) : 1, e = (n - 1) * 3, dur = (L ? n : n - 1) / FPS, D = [root[e] * k, root[e + 1] * k, root[e + 2] * k];
  return { name: R.name, src: R.src, n, loop: L, dur, q, hip, root, sg, D, v: Math.hypot(D[0], D[1]) / dur, c: [unrle(R.c[0], n), unrle(R.c[1], n)], mask: R.mask || null, fing: R.fing || null };
}
let PK = null; // все клипы лежат в одном файле, разбираются по мере надобности
export async function loadClips(names, dir = 'anim/') { // без аргумента — весь набор
  try { const o = await (PK ||= fetch(dir + 'all.json').then(r => { if (!r.ok) throw Error(r.status); return r.json(); })); for (const n of names || Object.keys(o.clips)) if (!CLIPS.has(n)) { if (o.clips[n]) CLIPS.set(n, parseClip(o.clips[n])); else console.warn('anim', n); } } catch (e) { PK = null; console.warn('anim', e.message); }
  return CLIPS;
}

/* ---------- маски ---------- */
const mk = f => { const m = new Float32Array(NJ); for (const k in f) m[J[k]] = f[k]; return m; }, AL = { aUL: 1, aLL: 1, hL: 1 }, AR = { aUR: 1, aLR: 1, hR: 1 }, HD = { neck: 1, head: 1 };
export const MASK = { full: new Float32Array(NJ).fill(1), up: mk({ spine: .75, chest: 1, ...HD, ...AL, ...AR }), body: null, arms: mk({ ...AL, ...AR }), armL: mk(AL), armR: mk(AR), head: mk(HD), low: mk({ hips: 1, lUL: 1, lLL: 1, ftL: 1, toL: 1, lUR: 1, lLR: 1, ftR: 1, toR: 1 }) };
MASK.body = MASK.full.slice(); MASK.body[J.neck] = MASK.body[J.head] = 0; // всё, кроме головы и шеи (их ведёт взгляд)
const maskOf = m => { if (!m) return MASK.full; if (typeof m !== 'string') return m; if (MASK[m]) return MASK[m]; const o = new Float32Array(NJ); for (const p of m.split('+')) { const a = MASK[p]; if (a) for (let i = 0; i < NJ; i++) o[i] = Math.max(o[i], a[i]); } return MASK[m] = o; };

/* ---------- кватернионы и векторы на массивах ---------- */
const W = new Float64Array(80); // рабочая память: смещения ниже
function qmul(o, i, a, j, b, k) { const x = a[j], y = a[j + 1], z = a[j + 2], w = a[j + 3], X = b[k], Y = b[k + 1], Z = b[k + 2], S = b[k + 3]; o[i] = w * X + x * S + y * Z - z * Y; o[i + 1] = w * Y - x * Z + y * S + z * X; o[i + 2] = w * Z + x * Y - y * X + z * S; o[i + 3] = w * S - x * X - y * Y - z * Z; }
function qimul(o, i, a, j, b, k) { const x = -a[j], y = -a[j + 1], z = -a[j + 2], w = a[j + 3], X = b[k], Y = b[k + 1], Z = b[k + 2], S = b[k + 3]; o[i] = w * X + x * S + y * Z - z * Y; o[i + 1] = w * Y - x * Z + y * S + z * X; o[i + 2] = w * Z + x * Y - y * X + z * S; o[i + 3] = w * S - x * X - y * Y - z * Z; } // conj(a)·b
function qrot(o, i, q, j, x, y, z) { const a = q[j], b = q[j + 1], c = q[j + 2], w = q[j + 3], u = 2 * (b * z - c * y), v = 2 * (c * x - a * z), t = 2 * (a * y - b * x); o[i] = x + w * u + b * t - c * v; o[i + 1] = y + w * v + c * u - a * t; o[i + 2] = z + w * t + a * v - b * u; }
function qnorm(o, i) { const l = 1 / (Math.sqrt(o[i] * o[i] + o[i + 1] * o[i + 1] + o[i + 2] * o[i + 2] + o[i + 3] * o[i + 3]) || 1); o[i] *= l; o[i + 1] *= l; o[i + 2] *= l; o[i + 3] *= l; }
function qlerp(o, i, a, j, b, k, t) { const d = a[j] * b[k] + a[j + 1] * b[k + 1] + a[j + 2] * b[k + 2] + a[j + 3] * b[k + 3]; let u = 1 - t, v = t; const c = Math.abs(d); if (c < .9995) { const h = Math.acos(c), s = 1 / Math.sin(h); u = Math.sin(u * h) * s; v = Math.sin(v * h) * s; } if (d < 0) v = -v; for (let n = 0; n < 4; n++) o[i + n] = a[j + n] * u + b[k + n] * v; qnorm(o, i); }
// кость вдоль d (ось −Y), +Z ближе к p; возвращает кватернион
function qaim(o, i, dx, dy, dz, px, py, pz) {
  let l = 1 / (Math.sqrt(dx * dx + dy * dy + dz * dz) || 1); const yx = -dx * l, yy = -dy * l, yz = -dz * l; let d = px * yx + py * yy + pz * yz, zx = px - yx * d, zy = py - yy * d, zz = pz - yz * d; l = Math.sqrt(zx * zx + zy * zy + zz * zz); if (l < 1e-5) { d = yz; zx = -yx * d; zy = -yy * d; zz = 1 - yz * d; l = Math.sqrt(zx * zx + zy * zy + zz * zz) || 1; } zx /= l; zy /= l; zz /= l;
  const xx = yy * zz - yz * zy, xy = yz * zx - yx * zz, xz = yx * zy - yy * zx, tr = xx + yy + zz; let s; if (tr > 0) { s = Math.sqrt(tr + 1) * 2; o[i + 3] = s / 4; o[i] = (yz - zy) / s; o[i + 1] = (zx - xz) / s; o[i + 2] = (xy - yx) / s; } else if (xx > yy && xx > zz) { s = Math.sqrt(1 + xx - yy - zz) * 2; o[i + 3] = (yz - zy) / s; o[i] = s / 4; o[i + 1] = (yx + xy) / s; o[i + 2] = (zx + xz) / s; } else if (yy > zz) { s = Math.sqrt(1 + yy - xx - zz) * 2; o[i + 3] = (zx - xz) / s; o[i] = (yx + xy) / s; o[i + 1] = s / 4; o[i + 2] = (zy + yz) / s; } else { s = Math.sqrt(1 + zz - xx - yy) * 2; o[i + 3] = (xy - yx) / s; o[i] = (zx + xz) / s; o[i + 1] = (zy + yz) / s; o[i + 2] = s / 4; }
}
function rotvec(o, i, a, j, b, k) { const x = a[j], y = a[j + 1], z = a[j + 2], w = a[j + 3], X = -b[k], Y = -b[k + 1], Z = -b[k + 2], S = b[k + 3]; let q0 = w * X + x * S + y * Z - z * Y, q1 = w * Y - x * Z + y * S + z * X, q2 = w * Z + x * Y - y * X + z * S, q3 = w * S - x * X - y * Y - z * Z; if (q3 < 0) { q0 = -q0; q1 = -q1; q2 = -q2; q3 = -q3; } const s = Math.sqrt(q0 * q0 + q1 * q1 + q2 * q2), f = s < 1e-7 ? 2 : 2 * Math.atan2(s, q3) / s; o[i] = q0 * f; o[i + 1] = q1 * f; o[i + 2] = q2 * f; }

/* ---------- выборка кадра ---------- */
const smp = { h: new Float64Array(3), r: new Float64Array(3), c: new Uint8Array(2) };
function rootAt(c, t, mir, o) { let k = 0; if (c.loop) { k = Math.floor(t / c.n); t -= k * c.n; } else t = cl(t, 0, c.n - 1); const i = Math.floor(t), f = t - i, a = i * 3, last = i + 1 >= c.n; for (let e = 0; e < 3; e++) { const p = c.root[a + e], q = last ? (c.loop ? c.D[e] : p) : c.root[a + 3 + e]; o[e] = p + (q - p) * f + k * c.D[e]; } if (mir) { o[0] = -o[0]; o[2] = -o[2]; } }
function sample(c, t, mir, Q) { // Q: NJ*4; таз и контакты — в smp
  const n = c.n, lp = c.loop; if (lp) { t %= n; if (t < 0) t += n; } else t = cl(t, 0, n - 1); const i1 = Math.min(Math.floor(t), n - 1), f = t - i1, i0 = i1 > 0 ? i1 - 1 : lp ? n - 1 : 0, i2 = i1 + 1 < n ? i1 + 1 : lp ? 0 : n - 1, i3 = i2 + 1 < n ? i2 + 1 : lp ? 0 : n - 1, f2 = f * f, f3 = f2 * f, w0 = -.5 * f + f2 - .5 * f3, w1 = 1 - 2.5 * f2 + 1.5 * f3, w2 = .5 * f + 2 * f2 - 1.5 * f3, w3 = -.5 * f2 + .5 * f3, q = c.q, B = NJ * 4;
  for (let j = 0; j < NJ; j++) { const g = c.sg[j], a = w0 * (i0 > i1 ? g : 1), b2 = w2 * (i2 < i1 ? g : 1), b3 = w3 * (i3 < i1 ? g : 1), o0 = i0 * B + j * 4, o1 = i1 * B + j * 4, o2 = i2 * B + j * 4, o3 = i3 * B + j * 4, o = (mir ? MIR[j] : j) * 4; for (let e = 0; e < 4; e++) Q[o + e] = q[o0 + e] * a + q[o1 + e] * w1 + q[o2 + e] * b2 + q[o3 + e] * b3; if (mir) { Q[o + 1] = -Q[o + 1]; Q[o + 2] = -Q[o + 2]; } qnorm(Q, o); }
  for (let e = 0; e < 3; e++) smp.h[e] = c.hip[i0 * 3 + e] * w0 + c.hip[i1 * 3 + e] * w1 + c.hip[i2 * 3 + e] * w2 + c.hip[i3 * 3 + e] * w3; if (mir) smp.h[0] = -smp.h[0];
  for (let s = 0; s < 2; s++) { const a = c.c[s][i1], b = c.c[s][i2]; smp.c[mir ? 1 - s : s] = f < .02 || a === b ? a : a && b ? (f < .5 ? a : b) : 0; }
}

/* ---------- габариты корпуса: снимаются с меша один раз на персонажа ---------- */
const TB = [[0, .80, 1.00, .94], [1, 1.00, 1.14, 1.06], [2, 1.14, 1.46, 1.22]], TN = 8, DEFT = (() => { const o = []; for (const [b, y0, y1, yb] of TB) { const a = { b, y0: y0 - yb, y1: y1 - yb, rx: new Float32Array(TN), zf: new Float32Array(TN), zb: new Float32Array(TN) }; for (let i = 0; i < TN; i++) { a.rx[i] = .19; a.zf[i] = .14; a.zb[i] = -.14; } o.push(a); } return o; })();
function torsoOf(P) { // сечения корпуса: бок — 85-й процентиль у боковой линии, перед и зад — у средней (торчащие полы и воротник не считаются)
  if (!P || !P.pos) return DEFT; if (P.mcT) return P.mcT; const o = [], pc = (a, k, d) => a.length > 3 ? (a.sort((p, q) => p - q), a[Math.floor(k * (a.length - 1))]) : d;
  for (const [b, y0, y1, yb] of TB) { const a = { b, y0: y0 - yb, y1: y1 - yb, rx: new Float32Array(TN), zf: new Float32Array(TN), zb: new Float32Array(TN) }; for (let k = 0; k < TN; k++) { const y = y0 + (y1 - y0) * k / (TN - 1), X = [], F = [], Z = []; for (let i = 0; i < P.n; i++) { if (P.si[i * 4] > 2 || Math.abs(P.pos[i * 3 + 1] - y) > .03) continue; const x = Math.abs(P.pos[i * 3]), z = P.pos[i * 3 + 2]; if (Math.abs(z) < .08) X.push(x); if (x < .1) (z > 0 ? F : Z).push(z); } a.rx[k] = cl(pc(X, .85, .17), .12, .205); a.zf[k] = cl(pc(F, .8, .14), .09, .21); a.zb[k] = cl(pc(Z, .2, -.12), -.18, -.08); } o.push(a); }
  return P.mcT = o;
}

/* ---------- проигрыватель ---------- */
const mkLayer = () => ({ c: null, t: 0, sp: 1, loop: true, mask: MASK.full, mir: false, hold: false, cb: null, move: false, out: .35, end: 0 });
const mkFoot = () => ({ on: false, code: 0, p: new Float64Array(3), kind: 0, yaw: 0, dy: 0, ox: 0, oy: 0, oz: 0, oa: 0, step: 0, st: 0, sd: .3, fx: 0, fz: 0, fa: 0, g: 0, fl: 0, ax: 0, ay: 0, az: 0, sl: 0, age: 0, yw: 0, wx: 0, wz: 0, has: false });
const T0 = new Float64Array(NJ * 4), T1 = new Float64Array(NJ * 4), SQ = new Float64Array(NJ * 4), h0 = new Float64Array(3), h1 = new Float64Array(3), r0 = new Float64Array(3), r1 = new Float64Array(3), G = new Float64Array(NJ * 4), PG = new Float64Array(NJ * 3), v = new Float64Array(24), cT = new Uint8Array(2);
const off = new Float64Array(NJ * 3); // смещения костей текущего персонажа
export class Mocap {
  constructor(h) {
    this.h = h; this.A = mkLayer(); this.B = mkLayer(); // тело и накладка (жест поверх)
    this.P = new Float64Array(NJ * 4); this.P1 = new Float64Array(NJ * 4); this.hp = new Float64Array(3); this.hp1 = new Float64Array(3); this.has = 0; // последние две выданные позы
    this.X = new Float64Array(NJ * 3 + 3); this.K = new Float64Array((NJ + 1) * 6); this.it = 0; this.id = 0; this.trig = 0; // инерционный переход
    this.F = [mkFoot(), mkFoot()]; this.drop = 0; this.fg = new Float64Array([.38, .38]); this.fw = 0; this.lift = 0; this.dt = 1 / 60;
    this.D = new Float64Array(12); this.DV = new Float64Array(12); this.dx = this.dz = this.dyaw = 0; this.collide = true; this.feet = true; this.slope = true; this.ground = null; this.breath = 1; this.ph = Math.random() * 6.28; this.lg = false; this.aw = 0; this.nd = 0; this.nn = 0; this.na = 0; this.next = null; this.live = false; this.sx = 0; this.sz = 0;
  }
  get name() { return this.A.c ? this.A.c.name : null; }
  // o: loop, speed (множитель), from (с), phase 0…1, fade (с), mask, mirror, hold (замереть на последнем кадре), move (самому двигать h.pos/h.yaw), cb, exact (без разброса скорости), sync (подобрать фазу ног), wait (дождаться подходящей фазы ног)
  play(name, o = {}) {
    const c = CLIPS.get(name); if (!c) { console.warn('mocap: нет клипа', name); return 0; }
    const m = o.mask === undefined ? c.mask : o.mask, L = m && m !== 'full' && m !== 'body' ? this.B : this.A;
    if (o.wait && L === this.A && this.A.c && this.A.c.loop) { const A = this.A, at = this.match(A.c, A.mir, c, !!o.mirror, 0); this.next = { name, o: { ...o, wait: false }, at }; return ((at - A.t % A.c.n + A.c.n) % A.c.n) / FPS / A.sp; }
    if (L === this.A) this.next = null; const lp = o.loop ?? c.loop; L.c = c; L.loop = lp; L.mask = maskOf(m); L.mir = !!o.mirror; L.hold = !!o.hold; L.cb = o.cb || null; L.move = !!o.move; L.out = o.fade ?? .35; L.end = 0;
    L.sp = (o.speed ?? 1) * (lp && !o.exact ? 1 + (Math.random() - .5) * .08 : 1); L.t = o.from !== undefined ? o.from * FPS : o.phase !== undefined ? o.phase * c.n : lp ? Math.random() * c.n : 0; if (o.sync && this.has) L.t = this.match(c, L.mir, null, false, 0); this.kick(o.fade ?? .35); this.live = true; return c.dur / L.sp;
  }
  stop(fade = .4) { if (this.A.c || this.B.c) { this.A.c = this.B.c = null; this.next = null; this.kick(fade); } }
  stopOver(fade = .35) { if (this.B.c) { this.B.c = null; this.kick(fade); } }
  setSpeed(vel) { const A = this.A; if (A.c && A.c.v > .05) A.sp = vel / A.c.v; } // подогнать темп ходьбы под скорость персонажа, м/с
  nod(n = 2, amp = .13, sp = 1) { this.nd = 0; this.nn = n; this.na = amp; this.ns = sp; } // кивок поверх клипа
  kick(f) { if (f > 0) this.trig = Math.max(.08, f); else { this.trig = 0; this.it = this.id = 0; this.has = 0; this.D.fill(0); this.DV.fill(0); for (const g of this.F) { g.has = g.on = false; g.step = 0; } } } // fade: 0 — жёсткая склейка
  snap() { this.kick(0); } // после телепорта персонажа: забыть прошлую позу и опору
  match(c, mir, c2, mir2, k2) { // кадр клипа c, где ноги ближе всего к текущей позе (или к кадру k2 клипа c2)
    let S = this.P, SA = this.P1; if (c2) { sample(c2, k2, mir2, T0); sample(c2, k2 + 2, mir2, T1); S = T0; SA = T1; } let best = 0, bd = 1e9; for (let i = 0; i < c.n; i++) { sample(c, i, mir, SQ); let d = 0; for (let g = 0; g < 4; g++) { const a = LEGS[g] * 4; d += 1 - Math.abs(S[a] * SQ[a] + S[a + 1] * SQ[a + 1] + S[a + 2] * SQ[a + 2] + S[a + 3] * SQ[a + 3]); } sample(c, c2 ? i + 2 : i - 2 * this.dt * FPS, mir, SQ); for (let g = 0; g < 4; g++) { const a = LEGS[g] * 4; d += (1 - Math.abs(SA[a] * SQ[a] + SA[a + 1] * SQ[a + 1] + SA[a + 2] * SQ[a + 2] + SA[a + 3] * SQ[a + 3])); } if (d < bd) { bd = d; best = i; } } return best;
  }
  adv(L, dt) { // время слоя; конец одиночного клипа
    const c = L.c; if (!c) return; L.t += dt * FPS * L.sp; if (!L.loop && L.t >= c.n - 1 - L.out * FPS * L.sp * (L.hold ? 0 : 1) && !L.end) { L.end = 1; const cb = L.cb; if (!L.hold) { if (L === this.B || !this.next) { L.c = null; this.kick(L.out + .1); } } if (cb) { L.cb = null; cb(this); } }
  }
  compose(Q, H, dtb) { // цель: процедурная поза (кости после h.update) + тело + накладка; dtb — сдвиг времени назад
    const b = this.h.bones, A = this.A, B = this.B; for (let j = 0; j < NJ; j++) { const q = b[BI[j]].quaternion, o = j * 4; Q[o] = q.x; Q[o + 1] = q.y; Q[o + 2] = q.z; Q[o + 3] = q.w; } const p = b[0].position; H[0] = p.x; H[1] = p.y - this.lift; H[2] = p.z; cT[0] = cT[1] = 9;
    if (A.c) { sample(A.c, A.t - dtb * FPS * A.sp, A.mir, SQ); const m = A.mask; for (let j = 0; j < NJ; j++) { const w = m[j]; if (w >= .999) { const o = j * 4; Q[o] = SQ[o]; Q[o + 1] = SQ[o + 1]; Q[o + 2] = SQ[o + 2]; Q[o + 3] = SQ[o + 3]; } else if (w > .001) qlerp(Q, j * 4, Q, j * 4, SQ, j * 4, w); } if (m[0] > .5) { H[0] = smp.h[0]; H[1] = smp.h[1]; H[2] = smp.h[2]; cT[0] = smp.c[0]; cT[1] = smp.c[1]; } }
    if (B.c) { sample(B.c, B.t - dtb * FPS * B.sp, B.mir, SQ); const m = B.mask; for (let j = 0; j < NJ; j++) { const w = m[j]; if (w > .001) qlerp(Q, j * 4, Q, j * 4, SQ, j * 4, w); } }
  }
  apply(h, dt) {
    h = h || this.h; this.h = h; this.dx = this.dz = this.dyaw = 0; if (h.rag) { this.snap(); return; } const b = h.bones, A = this.A, B = this.B; dt = Math.min(Math.max(dt, 1e-4), .1);
    if (!this.live && !A.c && !B.c && !this.trig) return;
    // высота таза у процедурной позы уже включает просадку по рельефу — вычтем её, дальше считаем сами
    this.lift = h.gy ? Math.min(h.gy[0], h.gy[1], 0) : 0;
    if (this.next && A.c) { const n = A.c.n, a = A.t % n, d = dt * FPS * A.sp; let e = this.next.at - a; if (e < 0) e += n; if (e <= d) { const x = this.next; this.next = null; const o = x.o; o.from ??= 0; this.play(x.name, o); } }
    // корень
    if (A.c) { rootAt(A.c, A.t, A.mir, r0); const c = A.c, t0 = A.t; this.adv(A, dt); rootAt(c, t0 + dt * FPS * A.sp, A.mir, r1); const x = r1[0] - r0[0], z = r1[1] - r0[1], y = h.yaw - r0[2], cs = Math.cos(y), sn = Math.sin(y); this.dx = x * cs + z * sn; this.dz = z * cs - x * sn; this.dyaw = r1[2] - r0[2]; if (A.move || (!A.c && this.mv)) { h.pos.x += this.dx; h.pos.z += this.dz; h.yaw += this.dyaw; h.root.rotation.y = h.yaw; } this.mv = A.move; }
    this.adv(B, dt);
    this.compose(T0, h0, 0); const c0 = cT[0], c1 = cT[1], legs = !!A.c && A.mask[0] > .5; if (legs) this.lg = true;
    if (this.trig) { if (!this.has) { const A0 = A.c, B0 = B.c; A.c = B.c = null; this.compose(this.P, this.hp, 0); A.c = A0; B.c = B0; this.P1.set(this.P); this.hp1.set(this.hp); this.has = 2; this.F[0].has = this.F[1].has = false; }
      if (this.has > 1) { this.compose(T1, h1, dt); this.start(this.trig, dt); } this.trig = 0; }
    // инерция: старая поза гаснет поверх новой
    if (this.it < this.id) { this.it = Math.min(this.id, this.it + dt); const t = this.it, K = this.K, X = this.X; for (let j = 0; j <= NJ; j++) { const o = j * 6, t1 = K[o + 5]; if (t >= t1) continue; const s = ((((K[o] * t + K[o + 1]) * t + K[o + 2]) * t + K[o + 3]) * t + K[o + 4]) * t + 1, x = X[j * 3] * s, y = X[j * 3 + 1] * s, z = X[j * 3 + 2] * s; if (j === NJ) { h0[0] += x; h0[1] += y; h0[2] += z; } else { const a = Math.sqrt(x * x + y * y + z * z), k = a < 1e-6 ? .5 : Math.sin(a / 2) / a; W[0] = x * k; W[1] = y * k; W[2] = z * k; W[3] = Math.cos(a / 2); qmul(T0, j * 4, W, 0, T0, j * 4); } } }
    // жизнь: дыхание и кивок
    if (A.c || B.c) { this.ph += dt * 1.7; const br = Math.sin(this.ph) * .010 * this.breath * (A.c && A.c.v > .1 ? .5 : 1); W[0] = Math.sin(br / 2); W[1] = W[2] = 0; W[3] = Math.cos(br / 2); qmul(T0, 8, T0, 8, W, 0); W[0] = -W[0] * .8; qmul(T0, 12, T0, 12, W, 0); }
    if (this.nn) { this.nd += dt * 1.9 * (this.ns || 1); if (this.nd >= this.nn) this.nn = 0; else { const k = this.nd % 1, i = Math.floor(this.nd), a = this.na * (i ? .65 : 1) * Math.sin(Math.min(1, k / .8) * PI) ** 2; W[0] = Math.sin(a * .5); W[1] = W[2] = 0; W[3] = Math.cos(a * .5); qmul(T0, 16, T0, 16, W, 0); W[0] = Math.sin(a * .2); W[3] = Math.cos(a * .2); qmul(T0, 12, T0, 12, W, 0); } }
    // запомнить позу до правок ИК (для скоростей переходов)
    this.P1.set(this.P); this.P.set(T0); this.hp1.set(this.hp); this.hp.set(h0); if (this.has < 2) this.has++;
    const f0 = this.F[0], f1 = this.F[1], busy = this.lg && !legs; // клип кончился: стопы доводим до процедурной стойки, потом отпускаем
    if (busy && this.it >= this.id && !f0.step && !f1.step && Math.abs(f0.ox) + Math.abs(f0.oz) + Math.abs(f0.oa) * .1 + Math.abs(f1.ox) + Math.abs(f1.oz) + Math.abs(f1.oa) * .1 < .002 && Math.abs(f0.oy) + Math.abs(f1.oy) < .001) this.lg = false;
    const near = h.lod === undefined || h.lod < 2;
    if (this.feet && near && this.lg) this.legs(h, dt, c0, c1, legs); else { this.F[0].on = this.F[1].on = false; h0[1] += this.lift; }
    if (near && this.collide && (A.c || B.c || this.it < this.id || this.aw > .02)) this.arms(h, dt);
    const p = b[0].position; p.set(h0[0], h0[1], h0[2]); for (let j = 0; j < NJ; j++) { const o = j * 4; b[BI[j]].quaternion.set(T0[o], T0[o + 1], T0[o + 2], T0[o + 3]); }
    // пальцы
    const fg = (B.c && B.c.fing ? B : A.c && A.c.fing ? A : null), on = fg || A.c || B.c ? 1 : 0; this.fw += (on - this.fw) * (1 - Math.exp(-dt * 8)); if (this.fw > .01) for (let s = 0; s < 2; s++) { const L = fg, t = L ? L.c.fing[L.mir ? 1 - s : s] : .38; this.fg[s] += (t - this.fg[s]) * (1 - Math.exp(-dt * 9)); if (h['hand' + 'LR'[s]]) continue; const c = (s ? 1 : -1) * this.fg[s], z = h.P ? 1 : 0, w = this.fw; const f = b[s ? 12 : 8].rotation, g = b[s ? 22 : 21].rotation, th = b[s ? 24 : 23].rotation; f.z += (c * .75 + (s ? .1 : -.1) * z - f.z) * w; g.z += (c * 1.05 + (s ? .16 : -.16) - g.z) * w; th.z += (c * .35 - th.z) * w; }
    if (!A.c && !B.c && !this.lg && this.it >= this.id && this.fw < .02 && this.aw < .02) { this.live = false; this.has = 0; }
  }
  start(f, dt) { // смещение старой позы относительно новой и его скорость → многочлен 5-й степени (Bollo, inertialization)
    this.it = 0; this.id = f; const X = this.X, K = this.K, P = this.P, Q = this.P1; for (let j = 0; j <= NJ; j++) {
      const o = j * 3, k = j * 6; let vx, vy, vz; if (j < NJ) { rotvec(X, o, P, j * 4, T0, j * 4); rotvec(v, 0, P, j * 4, Q, j * 4); rotvec(v, 3, T0, j * 4, T1, j * 4); vx = v[0] - v[3]; vy = v[1] - v[4]; vz = v[2] - v[5]; } else { for (let e = 0; e < 3; e++) X[o + e] = this.hp[e] - h0[e]; vx = this.hp[0] - this.hp1[0] - h0[0] + h1[0]; vy = this.hp[1] - this.hp1[1] - h0[1] + h1[1]; vz = this.hp[2] - this.hp1[2] - h0[2] + h1[2]; }
      const x0 = Math.sqrt(X[o] * X[o] + X[o + 1] * X[o + 1] + X[o + 2] * X[o + 2]); if (x0 < 1e-5) { K[k + 5] = 0; continue; } let v0 = Math.min(0, (vx * X[o] + vy * X[o + 1] + vz * X[o + 2]) / x0 / dt) / x0, t1 = f; if (v0 < 0) t1 = Math.max(.1, Math.min(f, -5 / v0)); v0 = Math.max(v0, -5 / t1); const a0 = Math.max(0, (-8 * v0 * t1 - 20) / (t1 * t1)), t2 = t1 * t1; // нормировано: x0 = 1
      K[k] = -(a0 * t2 + 6 * v0 * t1 + 12) / (2 * t2 * t2 * t1); K[k + 1] = (3 * a0 * t2 + 16 * v0 * t1 + 30) / (2 * t2 * t2); K[k + 2] = -(3 * a0 * t2 + 12 * v0 * t1 + 20) / (2 * t2 * t1); K[k + 3] = a0 / 2; K[k + 4] = v0; K[k + 5] = t1;
    }
  }
  /* ---------- стопы: в опоре точка касания прибита к миру ---------- */
  legs(h, dt, c0, c1, own) {
    const cy = Math.cos(h.yaw), sy = Math.sin(h.yaw), px = h.pos.x, py = h.pos.y, pz = h.pos.z, gr = this.ground || surf; let low = 0;
    for (let s = 0; s < 2; s++) { // мировая цель голеностопа и разворот стопы
      const f = this.F[s], sd = s ? -1 : 1, u = (s ? J.lUR : J.lUL) * 4; let kd = s ? c1 : c0; if (!own) kd = h.sp > .25 ? 0 : 3; const tolk = own ? 1 : .15;
      qrot(v, 0, T0, 0, sd * HW, 0, 0); const jx = h0[0] + v[0], jy = h0[1] + v[1], jz = h0[2] + v[2]; qmul(G, u, T0, 0, T0, u); qrot(v, 0, G, u, 0, -LTH, 0); const kx = jx + v[0], ky = jy + v[1], kz = jz + v[2]; qmul(G, u + 4, G, u, T0, u + 4); qrot(v, 0, G, u + 4, 0, -LSH, 0); const ax = kx + v[0], ay = ky + v[1], az = kz + v[2]; qmul(G, u + 8, G, u + 4, T0, u + 8);
      PG[s * 9] = jx; PG[s * 9 + 1] = jy; PG[s * 9 + 2] = jz; PG[s * 9 + 3] = kx; PG[s * 9 + 4] = ky; PG[s * 9 + 5] = kz;
      const wx = px + ax * cy + az * sy, wz = pz - ax * sy + az * cy; qrot(v, 0, G, u + 8, 1, 0, 0); let ya = Math.atan2(-v[2], v[0]) + h.yaw; f.ax = wx; f.az = wz;
      // земля под стопой
      let gt = gr(wx + f.ox, wz + f.oz, py + .5) - py; if (!f.on && f.has) { const a = Math.sin(ya) * .24, c = Math.cos(ya) * .24, k = ay > ANK + .015 ? 1 : 0; gt = Math.max(gt, gr(wx + f.ox + a, wz + f.oz + c, py + .5) - py, k ? gr(wx + f.ox + a * 2, wz + f.oz + c * 2, py + .5) - py : -9); } gt = cl(gt, -.42, .42); f.g = f.has ? f.g + (gt - f.g) * (1 - Math.exp(-dt * (gt > f.g ? 26 : 13))) : gt; // нога в воздухе заранее поднимается над бордюром
      // новый контакт / отрыв / переступание
      const tgtOn = kd > 0; if (!f.has) { f.has = true; f.ox = f.oy = f.oz = f.oa = 0; f.on = false; f.step = 0; f.fl = kd === 3 ? 1 : 0; f.dy = 0; }
      if (f.step) { f.st += dt / f.sd; if (f.st >= 1) { f.step = 0; f.ox = f.oy = f.oz = f.oa = 0; } }
      if (f.on && !tgtOn) { f.on = false; }
      f.fl += ((kd === 3 && !f.step ? 1 : 0) - f.fl) * (1 - Math.exp(-dt * 30));
      let X, Y, Z, yw, pit = 0; const o8 = u + 8;
      const e = Math.exp(-dt * 13); if (!f.on && !f.step) { f.ox *= e; f.oz *= e; f.oa *= e; } f.oy *= Math.exp(-dt * 20);
      // разворот стопы: рыскание — из опоры, остальное — из клипа
      if (f.on) { if (kd === 3) yw = f.yaw; else { yw = ya + f.oa; f.yaw = yw; } if (kd === 3) f.oa = wrap(f.yaw - ya); } else if (f.step) { const k = f.st, w = k * k * (3 - 2 * k); yw = f.fa + wrap(ya - f.fa) * w; pit = Math.sin(k * PI) * .28 * (1 - k); } else yw = ya + f.oa;
      const da = yw - ya; W[8] = 0; W[9] = Math.sin(da / 2); W[10] = 0; W[11] = Math.cos(da / 2); qmul(W, 12, W, 8, G, o8); // в осях корня
      if (f.fl > .01) { const a = (yw - h.yaw) / 2; W[16] = 0; W[17] = Math.sin(a); W[18] = 0; W[19] = Math.cos(a); qlerp(W, 12, W, 12, W, 16, f.fl); } if (pit) { W[16] = Math.sin(pit / 2); W[17] = W[18] = 0; W[19] = Math.cos(pit / 2); qmul(W, 12, W, 12, W, 16); }
      // наклон стопы по рельефу
      if (this.slope) { if (!f.on || f.age < .25) { const a = wx + f.ox, c = wz + f.oz, g1 = gr(a - Math.sin(yw) * .05, c - Math.cos(yw) * .05, py + .5), g2 = gr(a + Math.sin(yw) * .12, c + Math.cos(yw) * .12, py + .5), t = g2 - g1; f.sl += ((Math.abs(t) < .07 ? Math.atan(t / .17) : 0) * cl(1 - (ay - ANK) / .12, 0, 1) - f.sl) * (1 - Math.exp(-dt * 25)); } f.age = f.on ? f.age + dt : 0; if (Math.abs(f.sl) > .002) { const a = yw - h.yaw, k = Math.sin(-f.sl / 2); W[16] = Math.cos(a) * k; W[17] = 0; W[18] = -Math.sin(a) * k; W[19] = Math.cos(f.sl / 2); qmul(W, 12, W, 16, W, 12); } }
      // точка касания относительно голеностопа в мире
      qrot(v, 0, W, 12, 0, 0, 1); const pk = v[1] > .012 + Math.sin(f.sl) ? 1 : 2, pvz = pk === 1 ? HEEL : BALL, pvh = pk === 1 ? 0 : BH; // носок выше пятки — стоим на пятке, иначе на суставе пальцев
      qrot(v, 0, W, 12, 0, pvh - ANK, pvz); const ox = v[0] * cy + v[2] * sy, oy = v[1], oz = -v[0] * sy + v[2] * cy;
      if (f.step) { const k = f.st, w = k * k * (3 - 2 * k); X = f.fx + (wx - f.fx) * w; Z = f.fz + (wz - f.fz) * w; const d = Math.hypot(wx - f.fx, wz - f.fz); Y = py + f.g + Math.max(ay, ANK) + Math.sin(k * PI) * (.022 + .12 * Math.min(.3, d)) + Math.sin(pit) * .08; }
      else if (tgtOn) {
        if (!f.on) { // приземлились: прибиваем там, где стопа сейчас
          X = wx + f.ox; Z = wz + f.oz; Y = py + ay + f.g + f.oy; f.p[0] = X + ox; f.p[2] = Z + oz; f.p[1] = gr(f.p[0], f.p[2], py + .5); if (Math.abs(f.p[1] - py) > .45) f.p[1] = py; f.oy = cl(Y - (f.p[1] + pvh - oy), -.08, .08); f.on = true; f.kind = pk; f.yaw = yw;
        } else if (f.kind !== pk) { const po = f.kind === 1 ? HEEL : BALL, ph = f.kind === 1 ? 0 : BH; qrot(v, 3, W, 12, 0, ph - ANK, po); f.p[0] += ox - (v[3] * cy + v[5] * sy); f.p[2] += oz - (v[5] * cy - v[3] * sy); /* перекат: сперва поворот вокруг старой точки, потом новая */ f.p[1] = f.kind && Math.abs(f.p[1] - py) < .45 ? f.p[1] : py; f.kind = pk; }
        X = f.p[0] - ox; Z = f.p[2] - oz; Y = f.p[1] + pvh - oy + f.oy; f.ox = X - wx; f.oz = Z - wz;
        // клип хочет стопу в другом месте — переступаем по одной ноге
        const er = Math.hypot(f.ox, f.oz), oa = Math.abs(wrap(f.yaw - ya)), T = this.F[1 - s], tol = this.it < this.id ? .06 : .03 * tolk; if ((er > tol || oa > .3) && !T.step && !(T.on && Math.hypot(T.ox, T.oz) > er + .004) && (kd === 3 || er > .09)) { f.on = false; f.step = 1; f.st = 0; f.sd = .24 + Math.min(.16, er * .5); f.fx = X; f.fz = Z; f.fa = yw; }
      } else { X = wx + f.ox; Z = wz + f.oz; Y = py + ay + f.g + f.oy; qrot(v, 3, W, 12, 0, -ANK, BALL); let mn = v[4]; qrot(v, 3, W, 12, 0, -ANK, HEEL); mn = Math.min(mn, v[4]); qrot(v, 3, W, 12, 0, BH - ANK, BALL); { const y = v[4]; qmul(W, 16, W, 12, T0, u + 12); qrot(v, 3, W, 16, 0, -BH, .06); mn = Math.min(mn, y + v[4]); } const lo = Y + mn - py - f.g; if (lo < 0) Y -= lo; }
      f.code = kd; f.wx = X; f.wz = Z; f.ay = Y; f.yw = yw; const rx = X - px, rz = Z - pz; PG[s * 9 + 6] = rx * cy - rz * sy; PG[s * 9 + 7] = Y - py; PG[s * 9 + 8] = rx * sy + rz * cy; W[24 + s * 4] = W[12]; W[25 + s * 4] = W[13]; W[26 + s * 4] = W[14]; W[27 + s * 4] = W[15]; low = Math.min(low, f.on ? f.p[1] - py : f.g);
    }
    this.drop += (low - this.drop) * (1 - Math.exp(-dt * 14)); let dn = this.drop; const mx = LTH + LSH - .0012;
    for (let s = 0; s < 2; s++) { const o = s * 9, x = PG[o] - PG[o + 6], z = PG[o + 2] - PG[o + 8], hz = x * x + z * z, need = PG[o + 1] + dn - PG[o + 7] - Math.sqrt(Math.max(0, mx * mx - hz)); if (need > 0 && this.F[s].on) dn -= Math.min(need, .12); }
    h0[1] += dn;
    for (let s = 0; s < 2; s++) {
      const o = s * 9, u = (s ? J.lUR : J.lUL) * 4, jx = PG[o], jy = PG[o + 1] + dn, jz = PG[o + 2]; let dx = PG[o + 6] - jx, dy = PG[o + 7] - jy, dz = PG[o + 8] - jz; const L0 = Math.sqrt(dx * dx + dy * dy + dz * dz) || 1, L = cl(L0, .12, LTH + LSH - .0008); dx /= L0; dy /= L0; dz /= L0;
      let kx = PG[o + 3] - jx, ky = PG[o + 4] + dn - jy, kz = PG[o + 5] - jz; const d = kx * dx + ky * dy + kz * dz; kx -= dx * d; ky -= dy * d; kz -= dz * d; qrot(v, 0, W, 24 + s * 4, 0, 0, 1); const e = v[0] * dx + v[1] * dy + v[2] * dz; kx += (v[0] - dx * e) * .012; ky += (v[1] - dy * e) * .012; kz += (v[2] - dz * e) * .012; const l = Math.sqrt(kx * kx + ky * ky + kz * kz) || 1; kx /= l; ky /= l; kz /= l;
      const ca = cl((LTH * LTH + L * L - LSH * LSH) / (2 * LTH * L), -1, 1), sa = Math.sqrt(1 - ca * ca), tx = dx * ca + kx * sa, ty = dy * ca + ky * sa, tz = dz * ca + kz * sa; qaim(G, u, tx, ty, tz, kx, ky, kz); qaim(G, u + 4, dx * L - tx * LTH, dy * L - ty * LTH, dz * L - tz * LTH, kx, ky, kz);
      qimul(T0, u, T0, 0, G, u); qimul(T0, u + 4, G, u, G, u + 4); qimul(T0, u + 8, G, u + 4, W, 24 + s * 4);
    }
  }
  /* ---------- руки: цели (руль, предмет) и выталкивание кистей и локтей из корпуса, бёдер и головы ---------- */
  arms(h, dt) {
    this.aw += ((this.A.c || this.B.c ? 1 : 0) - this.aw) * (1 - Math.exp(-dt * 7));
    const b = h.bones; for (let j = 0; j < 3; j++) { const o = j * 4, B = b[j].position; if (!j) { G[0] = T0[0]; G[1] = T0[1]; G[2] = T0[2]; G[3] = T0[3]; PG[27] = h0[0]; PG[28] = h0[1]; PG[29] = h0[2]; } else { qrot(v, 0, G, o - 4, B.x, B.y, B.z); for (let e = 0; e < 3; e++) PG[27 + j * 3 + e] = PG[24 + j * 3 + e] + v[e]; qmul(G, o, G, o - 4, T0, o); } }
    { const n = b[3].position, k = b[4].position; qrot(v, 0, G, 8, n.x, n.y, n.z); PG[36] = PG[33] + v[0]; PG[37] = PG[34] + v[1]; PG[38] = PG[35] + v[2]; qmul(G, 12, G, 8, T0, 12); qrot(v, 0, G, 12, k.x, k.y, k.z); PG[36] += v[0]; PG[37] += v[1]; PG[38] += v[2]; qmul(G, 16, G, 12, T0, 16); }
    for (let s = 0; s < 2; s++) { const u = (s ? J.lUR : J.lUL) * 4; qrot(v, 0, T0, 0, s ? -HW : HW, 0, 0); for (let e = 0; e < 3; e++) PG[39 + s * 6 + e] = h0[e] + v[e]; qmul(W, 40, T0, 0, T0, u); qrot(v, 0, W, 40, 0, -LTH, 0); for (let e = 0; e < 3; e++) PG[42 + s * 6 + e] = PG[39 + s * 6 + e] + v[e]; }
    const Tb = torsoOf(h.P);
    for (let s = 0; s < 2; s++) {
      const u = (s ? J.aUR : J.aUL) * 4, sh = b[s ? 9 : 5].position, tg = s ? h.handR : h.handL; qrot(v, 0, G, 8, sh.x, sh.y, sh.z); const sx = PG[33] + v[0], sy = PG[34] + v[1], sz = PG[35] + v[2]; { qrot(v, 3, T0, u, 0, -1, 0); const a = ((h.look && h.look.abd || .04) + .05) * this.aw * Math.max(0, -v[4]) ** 2 * (s ? -.5 : .5); W[20] = W[21] = 0; W[22] = Math.sin(a); W[23] = Math.cos(a); qmul(T0, u, W, 20, T0, u); } qmul(G, u, G, 8, T0, u); qrot(v, 0, G, u, 0, -LUA, 0); let ex = sx + v[0], ey = sy + v[1], ez = sz + v[2]; qmul(G, u + 4, G, u, T0, u + 4); qrot(v, 0, G, u + 4, 0, -LFA, 0); let wx = ex + v[0], wy = ey + v[1], wz = ez + v[2]; qmul(G, u + 8, G, u + 4, T0, u + 8);
      let ch = 0; const D = this.D, o6 = s * 6; let c0x = wx, c0y = wy, c0z = wz; const w0x = wx, w0y = wy, w0z = wz, e0x = ex, e0y = ey, e0z = ez;
      if (tg && !tg.loc && tg.p) { const w = tg.w ?? 1, cy = Math.cos(h.yaw), sn = Math.sin(h.yaw), X = tg.p.x - h.pos.x, Z = tg.p.z - h.pos.z; wx += (X * cy - Z * sn - wx) * w; wy += (tg.p.y - h.pos.y - wy) * w; wz += (X * sn + Z * cy - wz) * w; ch = 1; c0x = wx; c0y = wy; c0z = wz; if (tg.f) { const fx = tg.f.x * cy - tg.f.z * sn, fz = tg.f.x * sn + tg.f.z * cy; qaim(W, 44, fx, tg.f.y, fz, s ? .15 : -.15, 1, 0); qlerp(G, u + 8, G, u + 8, W, 44, w); } }
      { const l = Math.hypot(wx - sx, wy - sy, wz - sz); W[75] = l; W[76] = Math.max(LUA + LFA - .012 - l, .0015); } // выталкивание не распрямляет руку сильнее, чем в клипе (иначе локоть щёлкает)
      for (let it = 0; it < 4; it++) { // локоть и кисть выталкиваем по очереди, пока оба не снаружи
        let mv = 0; { elbow(sx, sy, sz, wx, wy, wz, ex, ey, ez, s); ex = W[64]; ey = W[65]; ez = W[66]; }
        v[8] = ex; v[9] = ey; v[10] = ez; if (this.push(Tb, .026, 0)) { const x = v[8] - ex, y = v[9] - ey, z = v[10] - ez; ex = v[8]; ey = v[9]; ez = v[10]; if (!tg) { const q = cl((W[74] - .03) / .07, 0, 1), g = 1.9 - 1.1 * q * q * (3 - 2 * q); wx += x * g; wy += y * g; wz += z * g; } mv = 1; }
        for (let k = 0; k < 3; k++) { qrot(v, 0, G, u + 8, 0, k === 0 ? 0 : k === 1 ? -.07 : -.14, k === 1 ? .012 : .006); const r = k === 0 ? .034 : k === 1 ? .03 : .016, X = v[0], Y = v[1], Z = v[2]; v[8] = wx + X; v[9] = wy + Y; v[10] = wz + Z; if (this.push(Tb, r, tg ? 0 : 1)) { const a = v[8] - X, c = v[9] - Y, d = v[10] - Z; ex += (a - wx) * .5; ey += (c - wy) * .5; ez += (d - wz) * .5; wx = a; wy = c; wz = d; mv = 1; } }
        if (mv) ch = 1; else break;
      }
      // выталкивание меняется плавно: без щелчка при касании
      { W[56] = wx - c0x; W[57] = wy - c0y; W[58] = wz - c0z; W[59] = ex - e0x; W[60] = ey - e0y; W[61] = ez - e0z; const w = 60, e = Math.exp(-w * dt), U = this.DV; for (let i = 0; i < 6; i++) { const t = W[56 + i], q = o6 + i; if (this.has < 2 || tg) { D[q] = t; U[q] = 0; } else { const x = D[q] - t, c = U[q] + w * x; D[q] = t + (x + c * dt) * e; U[q] = (U[q] - c * w * dt) * e; } } }
      if (!tg && Math.abs(D[o6]) + Math.abs(D[o6 + 1]) + Math.abs(D[o6 + 2]) + Math.abs(D[o6 + 3]) + Math.abs(D[o6 + 4]) + Math.abs(D[o6 + 5]) < 2e-4) continue; wx = c0x + D[o6]; wy = c0y + D[o6 + 1]; wz = c0z + D[o6 + 2]; ex = e0x + D[o6 + 3]; ey = e0y + D[o6 + 4]; ez = e0z + D[o6 + 5];
      // поворот считаем относительно клипа: «рамка» руки до выталкивания → после; без смещения поза не меняется вовсе
      const lm = W[75]; W[75] = 9; elbow(sx, sy, sz, w0x, w0y, w0z, e0x, e0y, e0z, s); W[75] = lm; frame(sx, sy, sz, 48, 52); elbow(sx, sy, sz, wx, wy, wz, ex, ey, ez, s); frame(sx, sy, sz, 32, 36); const f = cl((W[70] - .10) / .2, 0, 1), fw = f * f * (3 - 2 * f);
      for (let e = 0; e < 2; e++) { const g = u + e * 4, a = 32 + e * 4, c = 48 + e * 4; if (fw < .999) this.twist(g, 60, e ? W[71] - W[64] : W[64] - sx, e ? W[72] - W[65] : W[65] - sy, e ? W[73] - W[66] : W[66] - sz); if (fw > .001) { W[56] = -W[c]; W[57] = -W[c + 1]; W[58] = -W[c + 2]; W[59] = W[c + 3]; qmul(W, a, W, a, W, 56); qmul(W, a, W, a, G, g); if (fw < .999) qlerp(W, a, W, 60, W, a, fw); } else { W[a] = W[60]; W[a + 1] = W[61]; W[a + 2] = W[62]; W[a + 3] = W[63]; } }
      qimul(T0, u, G, 8, W, 32); qimul(T0, u + 4, W, 32, W, 36); qimul(T0, u + 8, W, 36, G, u + 8);
    }
  }
  twist(o, w, x, y, z) { // W[w] = G[o], довёрнутая кратчайшей дугой так, чтобы кость смотрела вдоль (x,y,z)
    const l = 1 / (Math.sqrt(x * x + y * y + z * z) || 1); qrot(v, 12, G, o, 0, -1, 0); v[15] = x * l; v[16] = y * l; v[17] = z * l; W[60] = v[13] * v[17] - v[14] * v[16]; W[61] = v[14] * v[15] - v[12] * v[17]; W[62] = v[12] * v[16] - v[13] * v[15]; W[63] = 1.0001 + v[12] * v[15] + v[13] * v[16] + v[14] * v[17]; qnorm(W, 60); qmul(W, w, W, 60, G, o);
  }
  push(Tb, r, legs) { // точка v[8..10] → наружу; true, если сдвинули
    let hit = false; const x0 = v[8], y0 = v[9], z0 = v[10];
    for (let i = 0; i < 3; i++) { const T = Tb[i], o = T.b * 4, c = 27 + T.b * 3; W[56] = -G[o]; W[57] = -G[o + 1]; W[58] = -G[o + 2]; W[59] = G[o + 3]; qrot(v, 18, W, 56, v[8] - PG[c], v[9] - PG[c + 1], v[10] - PG[c + 2]); const y = v[19], pad = .035; if (y < T.y0 - (i ? 0 : pad) || y > T.y1) continue; const k = cl((y - T.y0) / (T.y1 - T.y0), 0, 1) * (TN - 1), a = Math.min(Math.floor(k), TN - 2), f = k - a, zf = T.zf[a] + (T.zf[a + 1] - T.zf[a]) * f, zb = T.zb[a] + (T.zb[a + 1] - T.zb[a]) * f, rx = T.rx[a] + (T.rx[a + 1] - T.rx[a]) * f + r, cz = (zf + zb) / 2, rz = (zf - zb) / 2 + r; const X = v[18] / rx, Z = (v[20] - cz) / rz, d = Math.sqrt(Math.sqrt(X * X * X * X + Z * Z * Z * Z + 2 * .75 * X * X * Z * Z)); if (d >= 1.04 || d < 1e-4) continue; const e = d < .96 ? 1 : 1 + (d - .96) * (d - .96) / .16, m = e / d; if (m <= 1.0001) continue; qrot(v, 18, G, o, v[18] * m, y, cz + (v[20] - cz) * m); v[8] = v[18] + PG[c]; v[9] = v[19] + PG[c + 1]; v[10] = v[20] + PG[c + 2]; hit = true; }
    if (legs) for (let i = 0; i < 2; i++) { const a = 39 + i * 6, dx = PG[a + 3] - PG[a], dy = PG[a + 4] - PG[a + 1], dz = PG[a + 5] - PG[a + 2], t = cl(((v[8] - PG[a]) * dx + (v[9] - PG[a + 1]) * dy + (v[10] - PG[a + 2]) * dz) / (LTH * LTH), .05, 1.02), R = .092 - .026 * t + r, x = v[8] - PG[a] - dx * t, y = v[9] - PG[a + 1] - dy * t, z = v[10] - PG[a + 2] - dz * t, d = Math.sqrt(x * x + y * y + z * z); if (d < R && d > 1e-4) { const m = R / d - 1; v[8] += x * m; v[9] += y * m; v[10] += z * m; hit = true; } }
    { qrot(v, 18, G, 16, 0, .085, .018); const x = v[8] - PG[36] - v[18], y = v[9] - PG[37] - v[19], z = v[10] - PG[38] - v[20], d = Math.sqrt(x * x + y * y * .72 + z * z), R = .098 + r; if (d < R && d > 1e-4) { const m = R / d - 1; v[8] += x * m; v[9] += y * m; v[10] += z * m; hit = true; } }
    return hit && (Math.abs(v[8] - x0) + Math.abs(v[9] - y0) + Math.abs(v[10] - z0) > 1e-5);
  }
}
// рамка руки по результату elbow(): W[a] — плечо, W[b] — предплечье, общая ось сгиба
function frame(sx, sy, sz, a, b) { qaim(W, a, W[64] - sx, W[65] - sy, W[66] - sz, -W[67], -W[68], -W[69]); const dx = W[71] - W[64], dy = W[72] - W[65], dz = W[73] - W[66]; qrot(v, 0, W, a, 1, 0, 0); qaim(W, b, dx, dy, dz, v[2] * dy - v[1] * dz, v[0] * dz - v[2] * dx, v[1] * dx - v[0] * dy); }
// локоть по плечу, запястью и подсказке: W[64..66] локоть, [67..69] вынос, [70] угол сгиба, [71..73] достижимое запястье
function elbow(sx, sy, sz, wx, wy, wz, ex, ey, ez, s) {
  let dx = wx - sx, dy = wy - sy, dz = wz - sz; const L0 = Math.sqrt(dx * dx + dy * dy + dz * dz) || 1, m0 = W[75], m1 = W[76], L = Math.min(L0 <= m0 ? Math.max(.10, L0) : m0 + m1 * (1 - Math.exp(-(L0 - m0) / m1)), LUA + LFA - .0004); dx /= L0; dy /= L0; dz /= L0; let kx = ex - sx, ky = ey - sy, kz = ez - sz; let d = kx * dx + ky * dy + kz * dz; kx -= dx * d; ky -= dy * d; kz -= dz * d; let l = Math.sqrt(kx * kx + ky * ky + kz * kz); W[74] = l; if (l < .02) { const g = 1 - l / .02; kx += (s ? -.01 : .01) * g; ky -= .012 * g; kz -= .02 * g; d = kx * dx + ky * dy + kz * dz; kx -= dx * d; ky -= dy * d; kz -= dz * d; l = Math.sqrt(kx * kx + ky * ky + kz * kz) || 1; } kx /= l; ky /= l; kz /= l;
  const ca = cl((LUA * LUA + L * L - LFA * LFA) / (2 * LUA * L), -1, 1), sa = Math.sqrt(1 - ca * ca); W[64] = sx + (dx * ca + kx * sa) * LUA; W[65] = sy + (dy * ca + ky * sa) * LUA; W[66] = sz + (dz * ca + kz * sa) * LUA; W[67] = kx; W[68] = ky; W[69] = kz; W[70] = PI - Math.acos(cl((LUA * LUA + LFA * LFA - L * L) / (2 * LUA * LFA), -1, 1)); W[71] = sx + dx * L; W[72] = sy + dy * L; W[73] = sz + dz * L;
}
const LEGS = [J.lUL, J.lLL, J.lUR, J.lLR];
