// Постановка: ракурсы на ходу, замедление, взрывы и пожары. Пока идёт план, «Сарай» держит дорогу сам
import * as THREE from 'three';
import { V, clamp, lerp, sstep, damp, dampAng, rnd, PI, TAU } from './util.js';
import { surf, free, nearest } from './world.js';
import { sweepCam } from './col.js';
import { Drv } from './ai.js';
const D2 = (a, b, c, d) => Math.hypot(a - c, b - d), a0 = V(), a1 = V(), a2 = V();
// камера не заходит в стены, машины и землю: отодвигаем её по лучу от того, на что смотрим
const clr = (G, a, p, own, r = .22) => { a0.subVectors(p, a); const L = a0.length(); if (L < .3) return p; a0.divideScalar(L); const l = sweepCam(a, a0, L + .25, r, G.cars, own) - .12; if (l < L) p.copy(a).addScaledVector(a0, Math.max(.7, l)); const gy = surf(p.x, p.z, p.y + 1) + .2; if (p.y < gy) p.y = gy; return p; };
const mid = (c, h = .75) => V(c.pos.x, c.y + h, c.pos.z), side = c => V(-c.fwd.z, 0, c.fwd.x);
/* каждый план: подготовка один раз, затем позиция и цель на каждом кадре */
const KIND = {
  // у самой земли на обочине: машина пролетает мимо, камера догоняет её взглядом
  low: { init(S, G, c) { const v = Math.max(c.speedAll(), 9), L = v * S.sec * (S.o.at ?? .55) + 2, f = S.o.path, s0 = f ? f.near(c.pos.x, c.pos.z) : 0, q = f ? f(Math.min(f.len - 2, s0 + L)) : { x: c.pos.x + c.fwd.x * L, z: c.pos.z + c.fwd.z * L, ux: c.fwd.x, uz: c.fwd.z }; let P = null; for (const s of [S.o.side || 1, -(S.o.side || 1)]) for (const o of [3.4, 2.9, 4.2, 5]) { if (P) break; const x = q.x - q.uz * o * s, z = q.z + q.ux * o * s; if (free(x, z, .35)) P = V(x, surf(x, z) + .38, z); } S.p = P || V(q.x - q.uz * 3.2, surf(q.x, q.z) + 1.4, q.z + q.ux * 3.2); S.l = mid(c, .5); }, step(S, G, c, dt) { const l = mid(c, .5); S.l.lerp(l, 1 - Math.exp(-dt * 15)); const d = S.p.distanceTo(l); S.fov = damp(S.fov, clamp(26 + 150 / (d + 4), 30, 58), 6, dt); if (d < 7) G.shake(.035 * (1 - d / 7)); }, fov: 34 },
  side: { step(S, G, c, dt) { const s = side(c).multiplyScalar(S.o.side || 1), m = mid(c, .72); S.p.copy(m).addScaledVector(s, S.o.r || 3.5).addScaledVector(c.fwd, lerp(1.6, -1.3, S.k)); S.p.y = c.y + .62; clr(G, m, S.p, c); S.l.copy(m).addScaledVector(c.fwd, .3); }, fov: 44 },
  // спереди, лицом назад: видно и «Сарай», и тех, кто за ним
  back: { step(S, G, c, dt) { const m = mid(c, .8), s = side(c); S.p.copy(m).addScaledVector(c.fwd, lerp(5.4, 4.4, S.k)).addScaledVector(s, (S.o.side || 1) * lerp(1.7, 1.0, S.k)); S.p.y = c.y + .95; clr(G, m, S.p, c); S.l.copy(m).addScaledVector(c.fwd, -7); S.l.y = c.y + .6; }, fov: 46 },
  wheel: { step(S, G, c) { const q = c.root.quaternion, x = (c.T.W / 2 + .46) * -(S.o.side || 1); S.p.set(x, .40, c.T.wb / 2 - 1.75).applyQuaternion(q).add(c.pos); S.l.set(x * .62, .30, c.T.wb / 2 + 3).applyQuaternion(q).add(c.pos); const gy = surf(S.p.x, S.p.z, c.y + 1) + .16; if (S.p.y < gy) S.p.y = gy; G.shake(.004); }, fov: 58 },
  drone: { init(S, G, c) { S.a = c.yaw + PI + (S.o.side || 1) * .5; }, step(S, G, c, dt) { S.a += dt * .16 * (S.o.side || 1); const h = lerp(S.o.h || 11, (S.o.h || 11) * 1.55, S.k), r = lerp(12, 17, S.k), m = mid(c, 1); S.p.set(m.x + Math.sin(S.a) * r, m.y + h, m.z + Math.cos(S.a) * r); clr(G, V(m.x, m.y + 3, m.z), S.p, null, .4); S.l.copy(m).addScaledVector(c.fwd, 3); }, fov: 48 },
  chase: { step(S, G, c) { const m = mid(c, .9); S.p.copy(m).addScaledVector(c.fwd, -lerp(6.4, 5.6, S.k)).addScaledVector(side(c), .9 * (S.o.side || 1)); S.p.y = c.y + 1.15; clr(G, m, S.p, c); S.l.copy(m).addScaledVector(c.fwd, 6); }, fov: 64 },
  // вокруг удара: замедление и медленный облёт
  orbit: { init(S, G, c) { S.a = S.o.a ?? G.viewYaw + PI; S.ct = S.o.at ? S.o.at.clone() : mid(c, .7); }, step(S, G, c, dt) { if (c && !S.o.at) S.ct.lerp(mid(c, .7), 1 - Math.exp(-dt * 8)); S.a += dt * (S.o.w ?? .5); const r = lerp(S.o.r || 6.2, (S.o.r || 6.2) * .86, S.k); S.p.set(S.ct.x + Math.sin(S.a) * r, S.ct.y + (S.o.h ?? .7), S.ct.z + Math.cos(S.a) * r); clr(G, S.ct, S.p, c); S.l.copy(S.ct); }, fov: 42 },
  // неподвижный план: точка и цель заданы
  still: { init(S, G, c) { S.p.copy(S.o.p); S.l.copy(S.o.l || mid(c)); }, step(S, G, c, dt) { if (S.o.mv) S.p.addScaledVector(S.o.mv, dt); const o = S.o.to || c; if (o) S.l.lerp(V(o.pos.x, (o.y ?? o.pos.y) + (S.o.ly ?? .7), o.pos.z), 1 - Math.exp(-dt * 9)); }, fov: 40 },
  // водитель через лобовое, камера внутри салона
  face: { step(S, G, c) { const q = c.root.quaternion; S.p.set(-.10 + S.k * .05, 1.03, .60).applyQuaternion(q).add(c.pos); S.l.set(.36, 1.03, c.T.cab[1] - .42).applyQuaternion(q).add(c.pos); G.shake(.0016); }, fov: 40, inn: 1 }
};
export class Stage {
  constructor(G) { this.G = G; G.stage = this; this.fires = []; this.sh = null; this.sl = null; this.gl = 0; }
  /* ---------- ракурсы ---------- */
  // план на sec секунд реального времени; пока он идёт, машину ведёт автопилот по дороге
  shot(kind, sec, o = {}) {
    const G = this.G, K = KIND[kind], c = o.car || G.pl.car || G.hero; if (this.sh) this.end(); if (G.cut && !o.over || G.ending) return Promise.resolve(0); const S = this.sh = { K, o, c, sec, t: 0, k: 0, p: V(), l: V(), fov: o.fov || K.fov }; K.init?.(S, G, c); K.step(S, G, c, .001);
    S.cut = { nofill: 1, dof: o.dof ?? .03, stage: 1, f: (dt, cam) => { K.step(S, G, S.c, dt); cam.position.copy(S.p); G.look.copy(S.l); G.fov = S.fov; S.cut.foc = S.l; } }; G.cut = S.cut; G.snap = 1; if (o.pilot !== 0 && G.pl.mode === 'car') this.pilot(o); return new Promise(r => S.res = r);
  }
  end() { const S = this.sh, G = this.G; if (!S) return; this.sh = null; if (G.cut === S.cut) { G.cut = null; G.snap = 1; const c = G.pl.car; G.camYaw = c ? c.yaw : G.pl.h.yaw; G.camP = .17; G.idleM = 9; G._t = null; G.camL = c ? 5.6 : 3; } this.pd = null; const c = G.pl.car; if (c) c.play = 1; S.res(1); }
  pilot(o = {}) { const G = this.G, c = G.pl.car; if (!c) return; const v = c.speedAll(), d = this.dr?.c === c ? this.dr : this.dr = Object.assign(Object.create(Drv.prototype), { G, c, p: null, s: 0, off: 0, st: 0, rev: 0, block: 0, ag: 0 }); let f = o.path; if (!f) { d.wander(); f = d.p; } else d.set(f); if (!f) return; const q = f(d.s); d.lane = clamp((c.pos.x - q.x) * -q.uz + (c.pos.z - q.z) * q.ux, -2.2, 2.2); Object.assign(d, { vmax: Math.max(o.v || 0, v, 7), al: 9, ram: 1, pass: 1, pw: 1, off: 0, offT: 0, st: 0, stk: 0, rev: 0, on: 1, done: false }); this.pd = d; }
  /* ---------- время ---------- */
  slow(k, sec, back = .45) { if (this.G.ending) return; this.sl = { k, t: sec, b: back, T: back }; const S = this.G.snd; if (S.on) S.burst(S.bb, 'lowpass', 170, .7, .55, .8, { f2: 46, a: .02 }); }
  /* ---------- огонь ---------- */
  explode(x, y, z, k = 1, o = {}) {
    const G = this.G, F = G.fx, d = D2(x, z, G.eye.x, G.eye.z), q = clamp(1.15 - d / 160); for (let i = 0; i < 26 * k; i++) { const a = rnd(TAU), u = rnd(0, 1.2), s = rnd(2, 9) * k; F.add({ x: x + rnd(-.5, .5), y: y + rnd(0, .6), z: z + rnd(-.5, .5), vx: Math.cos(a) * Math.cos(u) * s, vy: Math.sin(u) * s + 1, vz: Math.sin(a) * Math.cos(u) * s, l: rnd(.28, .75), s: rnd(.7, 1.5) * k, gr: 2.6, r: 13, gg: 5.2, b: 1.3, d: 3.2, k: 1 }); }
    F.add({ x, y: y + .6, z, l: .13, s: 7 * k, gr: 9, r: 9, gg: 6.5, b: 4, k: 1 }); F.spark(x, y + .3, z, 0, 0, 30); for (let i = 0; i < 26; i++) { const a = rnd(TAU), s = rnd(5, 15) * k; F.add({ x, y: y + .3, z, vx: Math.cos(a) * s, vy: rnd(3, 11), vz: Math.sin(a) * s, l: rnd(.6, 1.6), s: rnd(.05, .10), g: -9, r: 20, gg: 8, b: 2, k: 1 }); }
    for (let i = 0; i < 24 * k; i++) F.add({ x: x + rnd(-1, 1), y: y + rnd(.2, 1.6), z: z + rnd(-1, 1), vx: rnd(-2.4, 2.4), vy: rnd(1.6, 5.4), vz: rnd(-2.4, 2.4), l: rnd(1.6, 4.4), s: rnd(.7, 1.4) * k, gr: 1.5, r: .055, gg: .05, b: .05, a: .42, d: .9 }); for (let i = 0; i < 18; i++) { const a = i / 18 * TAU; F.add({ x: x + Math.cos(a), y: surf(x, z, y) + .15, z: z + Math.sin(a), vx: Math.cos(a) * 8, vy: .5, vz: Math.sin(a) * 8, l: rnd(.5, 1), s: .5, gr: 3, r: .34, gg: .29, b: .24, a: .2, d: 3 }); }
    G.snd.play?.('crash', { v: 1.5 * q, r: .62 }); G.snd.thunder(Math.max(.25, q), 0); G.snd.play?.('glass', { v: .7 * q, at: .08 }); G.shake(.16 * clamp(1.3 - d / 45)); this.gl = Math.max(this.gl, clamp(1.4 - d / 60)); (this.gp ||= V()).set(x, y + 1.6, z); if (o.own) { o.own.lights = false; o.own.engine = false; } const R = 9 * k;
    for (const c of G.cars) { if (c.off_ || c === o.own || c === o.skip) continue; const dx = c.pos.x - x, dz = c.pos.z - z, D = Math.hypot(dx, dz); if (D > R) continue; if (c.kin) c.ai?.wake(); c.sleep = 0; const f = (1 - D / R) * 9 * k; c.v.x += dx / (D || 1) * f; c.v.z += dz / (D || 1) * f; c.v.y = (c.v.y || 0) + f * .45; c.w.y += rnd(-1, 1) * f * .16; c.hurt(f * (o.dmg ?? 1.4)); }
    for (const p of G.peds.list) { if (!p.on || p.st === 'down' || p.own === 'case' && o.safe) continue; const dx = p.h.pos.x - x, dz = p.h.pos.z - z, D = Math.hypot(dx, dz); if (D < R * .8) { const f = (1 - D / R) * 9; p.hit(dx / (D || 1) * f, f * .45, dz / (D || 1) * f, 20); } else if (D < 45 && !p.own) p.flee(x, z, 9); }
    const P = G.pl; if (P.mode === 'foot' && !G.cut) { const dx = P.h.pos.x - x, dz = P.h.pos.z - z, D = Math.hypot(dx, dz); if (D < R * .75) P.knock(dx / (D || 1) * 6, 3, dz / (D || 1) * 6, 22 * (1 - D / R)); }
    if (o.burn !== 0) this.fire(o.own || { x, y, z }, o.burn || 14, k);
  }
  // o — точка или машина; t — сколько секунд горит
  fire(o, t = 12, k = 1) { const f = { o, t, T: t, k, s: 0 }; this.fires.push(f); return f; }
  burn(dt) {
    const G = this.G; this.fires = this.fires.filter(f => { f.t -= dt; const c = f.o.pos ? f.o : null; if (f.t < 0 || c?.off_) return false; const x = c ? c.pos.x + c.fwd.x * (c.T.L / 2 - .7) : f.o.x, z = c ? c.pos.z + c.fwd.z * (c.T.L / 2 - .7) : f.o.z, y = c ? c.y + .8 : f.o.y, d = D2(x, z, G.eye.x, G.eye.z); if (d > 170) return true; const e = Math.min(1, f.t / 3) * f.k; f.s += dt * 46 * (d > 60 ? .5 : 1); while (f.s > 1) { f.s--; const a = rnd(TAU), r = Math.sqrt(Math.random()) * .42 * f.k, u = 1 - r / (.45 * f.k), l = rnd(.28, .5) + u * .32 * f.k; G.fx.add({ x: x + Math.cos(a) * r, y: y + rnd(-.04, .10) * f.k, z: z + Math.sin(a) * r, vx: -Math.cos(a) * r * 1.1 + G.windV * .5, vy: (1.0 + u * 1.7) * lerp(.7, 1.2, f.k), vz: -Math.sin(a) * r * 1.1, l, s: rnd(.62, 1.05) * lerp(.6, 1.25, f.k) * e, gr: -1.1, r: 2.5, gg: .80 + u * .5, b: .10 + u * .10, k: 1 }); if (Math.random() < .22 && !f.o.clean) G.fx.add({ x: x + rnd(-.3, .3), y: y + .9 * f.k, z: z + rnd(-.3, .3), vx: .3 + G.windV, vy: rnd(1.4, 2.6), vz: rnd(-.3, .3), l: rnd(1.8, 3.6), s: .5 * f.k, gr: 1.1, r: .06, gg: .055, b: .055, a: .3 * e, d: .3 }); if (Math.random() < .06) G.fx.spark(x, y + .5, z, 0, 0, 1); } if (d < 26 && (f.sn = (f.sn || 0) - dt) < 0) { f.sn = rnd(.12, .4); G.snd.burst?.(G.snd.nb, 'bandpass', rnd(500, 1500), 1.4, .05 * (1 - d / 26) * e, rnd(.04, .14), { f2: 320 }); } return true; });
  }
  // огонь светит вокруг: забирает себе один из фонарных источников
  light(g) { const G = this.G, p = g.pts[g.pts.length - 1]; if (!p) return; let b = null, m = 45; for (const f of this.fires) { const o = f.o.pos || f.o, d = D2(o.x, o.z, G.eye.x, G.eye.z); if (d < m) { m = d; b = f; } } if (this.gl > .05 && this.gp) { p.position.copy(this.gp); p.color.set('#ffb066'); p.intensity = 900 * this.gl; return; } if (!b) return; const o = b.o.pos || b.o, t = G.t; p.position.set(o.x, (b.o.pos ? b.o.y + 1.5 : o.y + .75), o.z); p.color.set('#ff8436'); p.intensity = (34 + Math.sin(t * 17) * 5 + Math.sin(t * 29.3) * 4) * b.k * Math.min(1, b.t / 2) * lerp(.5, 1, g.night); }
  update(dt, dt0) {
    const G = this.G; this.burn(dt); if (this.gl > 0) { this.gl = Math.max(0, this.gl - dt0 * 5); G.expoK = 1 + this.gl * .9; if (!this.gl) G.expoK = 1; }
    const s = this.sl; if (s) { if (G.ending) this.sl = null; else if ((s.t -= dt0) > 0) G.slow = damp(G.slow, s.k, 16, dt0); else { s.b -= dt0; G.slow = lerp(1, s.k, clamp(s.b / s.T)); if (s.b <= 0) { G.slow = 1; this.sl = null; } } }
    const S = this.sh; if (!S) return; if (G.cut !== S.cut) { this.end(); return; } S.t += dt0; S.k = clamp(S.t / S.sec); if (this.pd) { const c = this.pd.c; if (c === G.pl.car && !c.crashing) { c.play = 0; c.hb = 0; this.pd.update(dt); } } if (S.t >= S.sec || S.t > .5 && G.story.nx) { G.story.nx = 0; this.end(); }
  }
}
