// Процедурные движения: руки на руле, посадка и высадка с дверью, дворники, антенна
import * as THREE from 'three';
import { V, clamp, lerp, sstep, k, damp, angDiff, rnd, pick, PI, TAU } from './util.js';
import { W, surf } from './world.js';
import { doorCut } from './carmodel.js';
import { LOOPS } from './human.js';

/* ---------- руки и корпус водителя ---------- */
const R = .185, HOME = { L: PI - .45, R: .45 }, v0 = V(), v1 = V();
const GEAR = [[0, 0], [-1, 1], [-1, -1], [0, 1], [0, -1], [1, 1]]; // схема коробки: вбок, вперёд
export function driver(c, h, dt, G) {
  const g = h.gr ||= { L: { f: HOME.L, t: 1, a: 0, b: 0 }, R: { f: HOME.R, t: 1, a: 0, b: 0 }, gear: c.gear, sh: 0, gx: 0, gz: 0, calm: 0, rest: 0, restT: rnd(3, 7), lat: 0, dlat: 0, fwd: 0, dfwd: 0, vert: 0, dvert: 0, vx: c.v.x, vy: c.v.y, vz: c.v.z, look: 0, lookT: rnd(2, 5), lkV: 0, bk: 0, horn: 0, ph: 0, nod: 0, ig: 0 };
  const rot = c.steer * 3.2, me = c === G.pl.car, C = h.carc ||= {}, sp = c.speed || 0;
  /* инерция: корпус водителя — груз на пружине */
  { const ax = (c.v.x - g.vx) / Math.max(dt, .004), ay = (c.v.y - g.vy) / Math.max(dt, .004), az = (c.v.z - g.vz) / Math.max(dt, .004); g.vx = c.v.x; g.vy = c.v.y; g.vz = c.v.z; const f = clamp(ax * c.fwd.x + az * c.fwd.z, -30, 30), l = clamp(ax * c.fwd.z - az * c.fwd.x, -22, 22), n = Math.max(1, Math.ceil(dt / .012)), q = dt / n; for (let i = 0; i < n; i++) { g.dfwd += (-g.fwd * 105 - g.dfwd * 12.5 - f * 1.35) * q; g.fwd += g.dfwd * q; g.dlat += (-g.lat * 95 - g.dlat * 11.5 - l * 6.4) * q; g.lat += g.dlat * q; g.dvert += (-g.vert * 260 - g.dvert * 17 - clamp(ay, -60, 60) * .85) * q; g.vert += g.dvert * q; } }
  C.lat = clamp(g.lat, -1.1, 1.1); C.fwd = clamp(g.fwd, -.16, .42); C.vert = clamp(g.vert, -.045, .05); C.st = damp(C.st || 0, clamp(c.steer * 2, -1, 1), 8, dt);
  /* взгляд: зеркала, поворот, назад через плечо */
  if ((g.lookT -= dt) < 0) { if (g.lkV) { g.lkV = 0; g.lookT = rnd(2.5, 7); } else { g.lkV = pick([.62, -.42, .30, -.75]); g.lookT = rnd(.45, 1.1); } } const rev = me && sp < -.6 && c.thr < 0 && Math.abs(sp) < 12; g.bk = damp(g.bk, rev ? 1 : 0, 4.5, dt); g.look = damp(g.look, rev ? 0 : g.lkV * (1 - Math.min(1, Math.abs(c.steer) * 3)), 7, dt); C.look = g.look; C.bk = g.bk; C.down = damp(C.down || 0, g.ig > 0 ? .22 : 0, 7, dt); C.tilt = Math.sin(h.t * .31) * .04;
  /* кивает в такт, когда играет радио */
  { const A = G.snd?.radio, a = A?.cur?.a, on = me && a && !a.paused && !A.talk && A.v > .3 && Math.abs(c.steer) < .2 ? 1 : 0; g.nod = damp(g.nod, on, 1.2, dt); g.ph = a && !a.paused ? a.currentTime * (globalThis.__bpm || 90) / 60 : g.ph + dt * 1.5; const b = g.ph % 1; C.nod = g.nod * (1 - Math.min(1, b * 2.4)) * (.7 + .3 * Math.sin(g.ph * PI / 2)); }
  /* коробка: рука уходит на рычаг, рычаг ходит по своей схеме */
  if (c.gear !== g.gear) { if (h.mesh.visible && Math.abs(c.gear - g.gear) < 6) g.sh = .62; g.gear = c.gear; } g.sh = Math.max(0, g.sh - dt); const gp = c.gear < 0 ? [1, -1] : GEAR[Math.min(5, c.gear)] || GEAR[0], mid = g.sh > .22 && g.sh < .40; g.gx = damp(g.gx, mid ? 0 : gp[1] * .15, 22, dt); g.gz = damp(g.gz, gp[0] * .11, 18, dt); c.lever.rotation.set(.12 + g.gx, 0, g.gz + Math.sin(h.t * 61) * .004 * (c.engine ? 1 : 0)); if (g.sh > 0) c.lever.updateWorldMatrix(false, true);
  /* одна рука отдыхает на рычаге, пока дорога прямая */
  const calm = Math.abs(c.steer) < .05 && Math.abs(C.lat) < .25 && sp > 4 && sp < 27; g.calm = calm ? g.calm + dt : 0; if (g.calm > g.restT) { if (!g.rest) g.rest = rnd(4, 9); } if (g.rest > 0) { g.rest -= dt; if (!calm || g.rest <= 0) { g.rest = 0; g.calm = 0; g.restT = rnd(4, 10); } }
  g.horn = damp(g.horn, me && G.inp.horn ? 1 : 0, 20, dt); g.ig = Math.max(0, g.ig - dt);
  c.wheel.updateWorldMatrix(true, false); const m = c.wheel.matrixWorld, at = (f, lift, rad = R) => V(Math.cos(f) * rad, Math.sin(f) * rad, .02 + lift).applyMatrix4(m);
  for (const [q, s] of [['L', 1], ['R', -1]]) {
    const H = g[q], O = g[q === 'L' ? 'R' : 'L'], psi = H.f + rot; let p; if (H.t < 1) { H.t = Math.min(1, H.t + dt / .21); const e = sstep(0, 1, H.t), f = lerp(H.a, H.b, e); H.f = f - rot; p = at(H.f, Math.sin(H.t * PI) * .05, R + Math.sin(H.t * PI) * .02); }
    else { const d = psi - HOME[q]; H.c = Math.abs(c.steer) < .04 && Math.abs(d) > .22 ? (H.c || 0) + dt : 0; if (H.c > (q === 'L' ? .35 : .7) && O.t >= 1) { H.c = 0; H.t = 0; H.a = psi; H.b = HOME[q] + rnd(-.1, .1); } else if (Math.abs(d) > 1.12 && O.t >= .75) { H.t = 0; H.a = psi; H.b = HOME[q] - Math.sign(d) * .52; } p = at(H.f, 0); }
    if (q === 'R') { let w = Math.max(clamp(g.sh > .46 ? (.62 - g.sh) / .16 : g.sh / .16), g.rest > 0 ? 1 : 0); H.w = damp(H.w || 0, g.sh > 0 || g.rest > 0 ? 1 : 0, g.rest > 0 && !g.sh ? 5 : 13, dt); w = H.w; if (w > .004) { c.lever.updateWorldMatrix(true, false); v0.copy(c.knob).add(v1.set(-.024, .036, -.034)).applyMatrix4(c.lever.matrixWorld); p.lerp(v0, w); p.y += Math.sin(w * PI) * .05; } if (g.ig > 0) { const w2 = sstep(0, .16, g.ig) * sstep(.62, .46, g.ig); v0.set(.17, c.T.belt - .16, c.T.cab[0] - .34).applyMatrix4(c.body.matrixWorld); p.lerp(v0, w2); } if (g.bk > .01) { v0.set(-.27, .98, c.T.cab[1] - .74).applyMatrix4(c.body.matrixWorld); p.lerp(v0, sstep(.15, .95, g.bk)); p.y += Math.sin(g.bk * PI) * .06; } if (g.horn > .02) { v0.set(-.03, .01, .045).applyMatrix4(m); p.lerp(v0, g.horn * (1 - H.w)); } h.handR = { p }; } else h.handL = { p };
  }
}

/* ---------- дверь ---------- */
const cuts = new WeakMap();
class Door {
  constructor(c) {
    this.c = c; const S = c.soft?.q && c.soft.g.visible ? c.soft : null, M = this.M = [c.shell, c.trimM, c.glass].map(m => S?.cp?.get(m) || m), sh = M[0].geometry; let D = cuts.get(sh); if (!D) { cuts.set(sh, D = doorCut(c.T, ...M.map(m => m.geometry))); if (S) for (const g of [D.rear, D.jamb, ...D.door]) if (g && !g.attributes.fc) S.bind(g); } this.D = D; this.old = M.map(m => m.geometry); M.forEach((m, i) => { if (D.body[i]) m.geometry = D.body[i]; }); const [PM, TM, GM] = M.map(m => m.material), mk = (g, m, cast) => { const x = new THREE.Mesh(g, m); x.castShadow = !!cast; x.receiveShadow = true; x.userData.ns = 1; if (S) { x.frustumCulled = false; if (cast) x.customDepthMaterial = S.depth; } return x; }, g = this.g = new THREE.Group(), q = new THREE.Group(); g.position.set(D.w - .012, 0, D.b - .004); q.position.set(-D.w + .012, 0, -D.b + .004); g.add(q); const [a, b, t, k2, gl] = D.door; if (a) q.add(mk(a, PM, 1)); q.add(mk(b, PM, 1)); if (t) q.add(mk(t, TM, 1)); q.add(mk(k2, TM)); const G2 = mk(gl, GM); G2.renderOrder = 3; q.add(G2); this.x = [mk(D.rear, GM), mk(D.jamb, PM)]; this.x[0].renderOrder = 3; c.body.add(g, ...this.x); this.q = q; this.a = 0;
  }
  set(a) { this.a = a; this.g.rotation.y = -a; }
  at(x, y, z, o = V()) { this.g.updateWorldMatrix(true, false); this.q.updateWorldMatrix(true, false); return o.set(x, y, z).applyMatrix4(this.q.matrixWorld); }
  close() { this.M.forEach((m, i) => m.geometry = this.old[i]); this.g.removeFromParent(); this.x.forEach(m => m.removeFromParent()); }
}
const OPEN = 1.12;
/* ---------- посадка и высадка ---------- */
export class Entry {
  constructor(P, c, out) {
    this.P = P; this.c = c; this.out = out; this.t = 0; const h = this.h = P.h, T = c.T, whole = c.trimM && !c.crashing; this.door = null; if (whole) try { this.door = new Door(c); } catch (e) { console.warn('door', e.message); } this.gz = this.door ? [this.door.D.a, this.door.D.b] : [T.cab[1] - .5, T.cab[0]]; this.w = T.W / 2; this.seat = c.seat; h.loopN = null; h.act = null; h.snapW = 0; h.lwF = 0; h.ft = null;
    c.body.updateWorldMatrix(true, false); const p = v0.copy(h.pos).applyMatrix4(new THREE.Matrix4().copy(c.root.matrixWorld).invert()); this.p0 = [p.x, p.z]; this.y0 = angDiff(c.yaw, h.yaw); this.d = out ? { open: [.0, .42], move: [.26, 1.12], shut: [1.16, 1.62], end: 1.62 } : { open: [.16, .66], move: [.60, 1.36], shut: [1.40, 1.86], end: 1.92 }; if (!this.door) this.d = out ? { open: [0, .01], move: [0, .62], shut: [.62, .63], end: .64 } : { open: [0, .01], move: [.1, .72], shut: [.72, .73], end: .76 };
    if (out) { h.root.visible = true; P.d.root.visible = false; }
  }
  // точка в осях кузова → мир
  w2(x, y, z, o = V()) { return o.set(x, y, z).applyMatrix4(this.c.body.matrixWorld); }
  step(dt, hurry) {
    const { c, h, P, d, w, gz, seat } = this, T = c.T; this.t += dt * (hurry ? 1.7 : 1); const t = this.t; c.v.x *= .8; c.v.z *= .8; c.brk = 1; c.body.updateWorldMatrix(true, false); const D = this.door, prev = D?.a || 0; let a;
    if (D) { a = OPEN * sstep(...d.open, t) * (1 - Math.pow(clamp((t - d.shut[0]) / (d.shut[1] - d.shut[0])), 1.7)); if (t > d.open[1] && t < d.shut[0]) a += Math.sin((t - d.open[1]) * 13) * .035 * Math.exp(-(t - d.open[1]) * 5); D.set(a); if (prev === 0 && a > 0) P.G.snd.latch?.(); if (prev > .02 && a <= .02 && t > d.shut[0]) { P.G.snd.door(); c.w && (c.w.z += .05); D.set(0); } }
    // u: 0 — стоит у двери, 1 — сидит
    let u = sstep(0, 1, clamp((t - d.move[0]) / (d.move[1] - d.move[0]))); if (this.out) u = 1 - u; this.u = u; const side = w + (D ? .52 : .44), zs = gz[0] + (D ? -.17 : .1), P0 = [side, zs], P1 = [w + .16, gz[0] + .22], P2 = [seat.x, seat.z], bz = (i, s) => (1 - s) ** 2 * P0[i] + 2 * s * (1 - s) * P1[i] + s * s * P2[i];
    let x = bz(0, u), z = bz(1, u), yaw = this.out ? lerp(1.35, 0, sstep(.18, .95, u)) : lerp(-PI / 2, 0, sstep(.22, .92, u)); if (!this.out) { const e = sstep(0, .22, t); x = lerp(this.p0[0], x, e); z = lerp(this.p0[1], z, e); yaw = this.y0 + angDiff(this.y0, yaw) * sstep(0, .26, t); } else if (t > d.shut[0]) { const e = sstep(d.shut[0], d.shut[1], t); yaw += -.5 * Math.sin(e * PI); z -= .10 * e; }
    const lw = sstep(.30, .97, u), gy = surf(...(q => [q.x, q.z])(this.w2(x, 0, z, v1)), c.y + 1), sy = this.w2(x, seat.y - .24, z, v0).y; h.pos.set(v0.x, lerp(gy, sy, lw), v0.z); h.yaw = c.yaw + yaw; h.sp = 0; h.lwF = lw; h.loop = LOOPS.drive; const mv = u > .02 && u < .98;
    // ноги: сначала дальняя, потом ближняя; пока нога не перенесена, стопа стоит на земле
    const cy = Math.cos(yaw), sn = Math.sin(yaw), loc = (X, Y, Z) => { const q = this.w2(X, Y, Z, V()); q.sub(h.pos); const c2 = Math.cos(h.yaw), s2 = Math.sin(h.yaw); return [q.x * c2 - q.z * s2, q.y, q.x * s2 + q.z * c2]; }, G1 = (X, Z) => { const q = this.w2(X, 0, Z, V()); return surf(q.x, q.z, c.y + 1); };
    const foot = (outX, outZ, inX, inZ, s0, s1) => { const e = sstep(s0, s1, u), l = Math.sin(e * PI), A = loc(outX, 0, outZ); A[1] = G1(outX, outZ) - h.pos.y + .085; const B = loc(inX, .245 + .16, inZ); return [lerp(A[0], B[0], e), lerp(A[1], B[1], e) + l * .20, lerp(A[2], B[2], e), e]; };
    const fL = foot(w + .34, gz[0] + .10, seat.x + .115, seat.z + .58, .52, .92), fR = foot(w + .20, gz[0] + .02, seat.x - .115, seat.z + .60, .06, .50), duck = Math.sin(clamp(u) ** .85 * PI), k1 = sstep(.02, .12, u) * sstep(1, .97, u) || 0; this.duck = duck;
    h.over = (Q, I) => { if (u > .01) { for (const [q, f] of [['pL', fL], ['pR', fR]]) { Q[I[q + 'x']] = lerp(Q[I[q + 'x']], f[0], 1); Q[I[q + 'y']] = f[1]; Q[I[q + 'z']] = f[2]; Q[I[q + 'p']] = lerp(0, -.6, f[3]); Q[I[q + 'w']] *= 1 - u; } } Q[I.sx] += duck * .30; Q[I.cx] += duck * .22; Q[I.nx] += duck * .34 - lw * 0; Q[I.sz] += -duck * .20 * (this.out ? 1 : 1); Q[I.hy] -= duck * .13 * (1 - lw); Q[I.ny] += (this.out ? .35 : -.25) * duck; };
    // руки: ручка двери, край двери, руль, внутренняя ручка
    const Hd = D?.D, set = (q, p, wt) => { if (wt > .005) h[q] = { p, w: wt }; else h[q] = null; }; h.handL = h.handR = null; c.wheel.updateWorldMatrix(true, false); const whl = f => V(Math.cos(f) * R, Math.sin(f) * R, .02).applyMatrix4(c.wheel.matrixWorld), grab = sstep(.45, .8, u);
    if (D) {
      if (!this.out) { const o = sstep(.02, .14, t) * sstep(.62, .50, t); if (o > 0) set('handL', D.at(Hd.w + .03, Hd.yb - .115, Hd.a + .13), o); else if (t > d.shut[0] - .16) { const s = sstep(d.shut[0] - .16, d.shut[0] - .02, t) * sstep(d.end + .02, d.shut[1] - .06, t), q = whl(HOME.L); q.lerp(D.at(Hd.w - .11, .66, Hd.a + .36), s); set('handL', q, 1); } else if (grab > 0) set('handL', whl(HOME.L), grab); if (u > .1) { const s = sstep(.1, .3, u), q = V().copy(this.w2(.30, seat.y + .16, seat.z + .16)); q.lerp(whl(HOME.R), sstep(.55, .85, u)); set('handR', q, s); } }
      else { const o = sstep(0, .10, t) * sstep(.62, .42, t); if (o > 0) set('handL', D.at(Hd.w - .11, .66, Hd.a + .36), o); if (u > .25 && u < .98) set('handR', whl(HOME.R), sstep(.25, .6, u)); const s = sstep(d.shut[0] - .10, d.shut[0] + .04, t) * sstep(d.shut[1] + .02, d.shut[1] - .12, t); if (s > 0) set('handR', D.at(Hd.w + .035, Hd.yb - .02, Hd.a + .12), s); }
    } else if (grab > 0) { set('handL', whl(HOME.L), grab); set('handR', whl(HOME.R), grab); }
    h.update(dt, { speed: 0, yaw: h.yaw, ground: u < .02 && !this.out, fid: 0 }); h.root.rotation.y = h.yaw;
    return t >= d.end;
  }
  end() { const h = this.h; this.door?.close(); h.lwF = null; h.over = null; h.handL = h.handR = null; h.lw = 0; h.loop = null; h.loopN = null; h.ft = null; h.sg = null; }
}

/* ---------- дворники и антенна «Сарая» ---------- */
export class Gadgets {
  constructor(c) {
    this.c = c; const T = c.T, B = c.body, bk = new THREE.MeshStandardMaterial({ color: '#0b0b0d', roughness: .45 }), cr = new THREE.MeshStandardMaterial({ color: '#b9bcc0', roughness: .2, metalness: .9 }), [z0, z1] = T.cab, yb = T.belt, yr = T.H - .035, sl = Math.atan2(z0 - z1, yr - yb); this.t = 0; this.on = 0; this.w = [];
    for (const [x, L] of [[.30, .50], [-.24, .46]]) { const base = new THREE.Group(), arm = new THREE.Group(), bx = (w, h, d, y, z, m) => { const q = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), m); q.position.set(0, y, z); q.userData.ns = 1; arm.add(q); return q; }; base.position.set(x, yb + .035, z0 + .030); base.rotation.x = -(PI / 2 - sl) + PI / 2; base.rotation.set(-sl, 0, 0); bx(.012, L * .55, .010, L * .27, .020, bk); const bl = new THREE.Group(); bl.position.set(0, L * .55, .012); const b = new THREE.Mesh(new THREE.BoxGeometry(.010, L, .014), bk); b.userData.ns = 1; bl.add(b); arm.add(bl); base.add(arm); B.add(base); this.w.push({ arm, bl, L }); }
    const A = this.an = []; let par = B; const N = 5, H = .15; for (let i = 0; i < N; i++) { const g = new THREE.Group(), r = .0032 - i * .0004, m = new THREE.Mesh(new THREE.CylinderGeometry(r - .0003, r, H, 6).translate(0, H / 2, 0), cr); m.userData.ns = 1; g.add(m); g.position.set(...(i ? [0, H, 0] : [-T.W / 2 + .13, yb + .012, z0 + .10])); par.add(g); par = g; A.push({ g, x: 0, z: 0, dx: 0, dz: 0 }); } this.rot0 = -.42; this.q = new THREE.Quaternion(); this.pv = V(); this.v = V();
  }
  update(dt, rain, G) {
    const c = this.c, n = Math.max(1, Math.ceil(dt / .008)), h = dt / n; if (dt <= 0) return;
    // дворники: ход туда-обратно, у края резина переваливается; без дождя доходят до упора и ложатся
    const want = c.engine && !c.dead && rain > .06, sp = rain > .55 ? 1.45 : .85; if (want) this.on = 1; if (this.on) { const p = this.t; this.t += dt * sp; if (!want && Math.floor(this.t) !== Math.floor(p)) { this.on = 0; this.t = 0; } if (Math.floor(this.t * 2) !== Math.floor(p * 2) && G && c === G.pl.car) G.snd.wipe?.(); } const f = this.t % 1, e = .5 - .5 * Math.cos(f * TAU), d = Math.sin(f * TAU); this.w.forEach((q, i) => { q.arm.rotation.z = lerp(1.50, -.12, e) * (i ? 1 : 1); q.bl.rotation.x = clamp(-d * .5, -.35, .35) * .12; q.bl.rotation.y = -clamp(d * 3, -1, 1) * .35; });
    // антенна: пять звеньев, каждое тянется за предыдущим
    const Q = c.root.quaternion, iv = this.q.copy(Q).invert(), a = v0.copy(c.v).sub(this.pv).divideScalar(Math.max(dt, .004)); if (a.length() > 90) a.setLength(90); this.pv.copy(c.v); a.applyQuaternion(iv); const wn = v1.copy(c.v).applyQuaternion(iv), dr = clamp(wn.z * Math.abs(wn.z) * .00042, -.12, .16), bz = c.engine ? Math.sin(performance.now() * .19) * .10 * (1 + c.rpm) : 0, bump = (this._y ??= c.pos.y, (c.pos.y - this._y) / Math.max(dt, .004)); this._y = c.pos.y; this.an.forEach((s, i) => { const kf = 340 - i * 45; for (let j = 0; j < n; j++) { s.dx += (-s.x * kf - s.dx * 5.5 - (a.z * .50 + bz + bump * Math.sin(i * 2.1 + this.t) * .8) + -dr * kf * (.4 + i * .2)) * h; s.x += s.dx * h; s.dz += (-s.z * kf - s.dz * 5.5 + a.x * .50 + bz * .4) * h; s.z += s.dz * h; } s.x = clamp(s.x, -.4, .4); s.z = clamp(s.z, -.4, .4); s.g.rotation.set((i ? 0 : this.rot0) + s.x, 0, s.z); });
  }
}
