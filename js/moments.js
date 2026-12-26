// Постановочные моменты миссий 1–10: короткий план на ходу, руль и цели остаются у игрока
import * as THREE from 'three';
import { V, clamp, lerp, rnd, PI, TAU } from './util.js';
import { W, surf, depth, free, nearest, route, query, addBox } from './world.js';
import { Drv, track } from './ai.js';
const D2 = (a, b, c, d) => Math.hypot(a - c, b - d), halt = c => { c.thr = 0; c.brk = 1; c.hb = 0; c.steerIn = 0; if (c.ai) c.ai.on = 0; };

export const Moments = {
  // план, если «Сарай» на ходу и ничего не мешает
  sight(kind, sec, o = {}) { const G = this.G; if (!this.cine()) return 0; G.stage.shot(kind, sec, o); return 1; },
  // отдельная сценка на sec секунд; f(доля, секунды, камера); пропускается кнопкой
  async film(sec, f, o = {}) {
    const G = this.G; if (G.cut || G.ending) return; let t = 0; const c = { nofill: 1, film: sec, dof: o.dof ?? .04, f: (dt, cam) => { t += dt; G.fov = 42; f(clamp(t / sec), t, cam, dt); } }; G.cut = c; G.snap = 1; this.nx = 0; await this.until(() => t >= sec || t > .5 && this.nx || G.cut !== c); this.nx = 0; if (G.cut === c) { G.cut = null; G.snap = 1; }
  },
  // дорога впереди по ходу машины
  ahead() { const G = this.G, d = Object.assign(Object.create(Drv.prototype), { G, c: G.hero, p: null, s: 0, off: 0, st: 0, rev: 0, block: 0, ag: 0 }); d.wander(); return d.p; },
  /* ---------- свет в районе ---------- */
  power(k) { const g = this.G.g; g.pw = k; g.nightCb?.(g.night); },
  async blackout(sec) {
    const G = this.G; if (G.g.night < .35) return; this.power(0); G.snd.burst?.(G.snd.bb, 'lowpass', 120, .8, .5, .9, { f2: 40, a: .02 }); try { await this.wait(sec); for (const [k, t] of [[.7, .07], [0, .22], [.8, .06], [.1, .30], [1, 0]]) { this.power(k); await this.wait(t); } } finally { this.power(1); }
  },
  /* ---------- м1: друзья встречают строем ---------- */
  async parade(x, z) {
    const G = this.G, K = ['vika', 'dyusha', 'roma'].map(k => G.fc[k]), n0 = nearest(x, z, true), H = G.hero.pos; let n = null; // прямой свободный кусок дороги рядом, на котором не стоит «Сарай»
    for (const o of [0, 9, -9, 18, -18, 27, -27, 36, -36]) { const c = nearest(n0.x + n0.ux * o, n0.z + n0.uz * o, true); if ([-11, -6.4, 0, 6.4, 11].every(k => { const X = c.x + c.ux * k, Z = c.z + c.uz * k, m = nearest(X, Z, true); return m.d < .7 && Math.abs(m.ux * c.uz - m.uz * c.ux) < .12 && free(X + c.uz * 1.9, Z - c.ux * 1.9, 1.1) && free(X - c.uz * 2.1, Z + c.ux * 2.1, .4) && D2(H.x, H.z, X, Z) > 5.2; })) { n = c; break; } } if (!n) return;
    const y = Math.atan2(n.ux, n.uz), q = k => [n.x + n.ux * k * 6.4 + n.uz * 1.9, n.z + n.uz * k * 6.4 - n.ux * 1.9];
    const d0 = G.traffic.dens; G.traffic.dens = 0; for (const c of G.cars) if (!c.off_ && c !== G.hero && !K.includes(c) && !c.keep && D2(c.pos.x, c.pos.z, n.x, n.z) < 26) { c.off_ = 1; c.root.visible = false; c.pos.y = -300; } K.forEach((c, i) => { G.show(c, ...q(1 - i), y, { drop: 0, lights: false }); c.dropT = 0; c.keep = 1; halt(c); }); const on = [0, 0, 0], X = n.x - n.uz * 2.1, Z = n.z + n.ux * 2.1;
    await this.film(5.8, (k, t, cam) => { const s = lerp(9.8, -11.2, k * k * (3 - 2 * k)), e = clamp((k - .60) / .28), tq = e * e * (3 - 2 * e); cam.position.set(X + n.ux * s, surf(X + n.ux * s, Z + n.uz * s) + .62, Z + n.uz * s); const u = s + lerp(-3.4, 6.5, tq); /* в конце оглядываемся на весь строй */ G.look.set(n.x + n.ux * u + n.uz * 1.9, surf(n.x, n.z) + .66, n.z + n.uz * u - n.ux * 1.9); K.forEach((c, i) => { if (!on[i] && t > .5 + i * 1.25) { on[i] = 1; c.lights = true; c.engine = true; c.dropT = .10; G.snd.tone?.(330 + i * 40, .16, .05, 'square'); } }); });
    G.traffic.dens = d0; for (const c of K) c.keep = 0;
  },
  /* ---------- м2: балка срывается за кормой ---------- */
  async dropBeam(q, p) {
    const G = this.G, P = q.gate, b = P?.o?.children.find(c => c.type === 'Group'); if (!b) return; if (!this.sight('back', 2.9, { path: p, v: 14, fov: 50 })) return; P.sw = null; for (const c of G.cars) if (!c.off_ && c !== G.pl.car && !c.keep && D2(c.pos.x, c.pos.z, q.x, q.z) < 16) { c.off_ = 1; c.root.visible = false; c.pos.y = -300; } await this.wait(.45); G.snd.crash(5, .6); G.fx.spark(q.x, surf(q.x, q.z) + 2.7, q.z, 0, 0, 16); const y0 = b.position.y, L = P.o.children && 1.4 + .02; let v = 0; G.stage.slow(.38, .9); await this.until(dt => { v -= 9.81 * dt; b.position.y += v * dt; b.rotation.z = Math.min(.05, b.rotation.z + dt * .1); if (b.position.y < y0 - L) { b.position.y = y0 - L; b.rotation.z = 0; return true; } return false; });
    G.snd.crash(15, 1); G.shake(.07); for (let i = 0; i < 14; i++) G.fx.dust(q.x + rnd(-2.4, 2.4) * q.uz, surf(q.x, q.z) + .2, q.z - rnd(-2.4, 2.4) * q.ux); this.fw(async () => { await this.until(() => D2(q.x, q.z, G.eye.x, G.eye.z) > 60 && !G.sees(q.x, q.z)); P.o.visible = false; P.col.forEach(o => o.on = false); });
  },
  /* ---------- м5: экипаж не вписывается и находит столб ---------- */
  async wreck5(F) {
    const G = this.G; let n = 0; while (!F.end && n < 40) {
      n++; await this.until(() => F.end || this.cine() && G.hero.speedAll() > 9); if (F.end) return; const p = this.ahead(); if (!p) { await this.wait(1.5); continue; } const s0 = p.near(G.eye.x, G.eye.z), a0 = p(s0); if (a0.ux * G.hero.fwd.x + a0.uz * G.hero.fwd.z < .8) { await this.wait(1.2); continue; }
      let P = null, sd = 1; for (let u = s0 + 26; u < Math.min(p.len - 30, s0 + 100) && !P; u += 3) { const q = p(u); if (Math.abs(p.kap(u)) > .008) continue; query(q.x, q.z, 9, o => { if (P || !o.pole || !o.on || o.brk) return; const l = (o.x - q.x) * -q.uz + (o.z - q.z) * q.ux, d = (o.x - q.x) * q.ux + (o.z - q.z) * q.uz; if (Math.abs(d) < 2 && Math.abs(l) > 3.6 && Math.abs(l) < 8.2) { P = { x: o.x, z: o.z, s: u + d }; sd = Math.sign(l); } }); } if (!P) { await this.wait(1.5); continue; }
      let t = 0, ok = 0; await this.until(dt => { t += dt; const s = p.near(G.eye.x, G.eye.z), q = p(s); if (s > P.s + 5) ok = D2(q.x, q.z, G.eye.x, G.eye.z) < 5 && this.cine(); return ok || t > 9 || F.end || s > P.s + 22; }); if (!ok) continue; const L = G.police.cars, i = [2, 1, 0].find(i => L[i] && L[i] !== G.pl.car && (L[i].off_ || !G.sees(L[i].pos.x, L[i].pos.z))); if (i === undefined) continue; const c = this.prow(i); if (!c) continue;
      const a = p(P.s - 32), x = a.x - a.uz * sd * 1.2, z = a.z + a.ux * sd * 1.2; this.roll(c, x, z, Math.atan2(P.x - x, P.z - z), 23); this.sight('still', 3.1, { p: this.aside(p, P.s + 9, sd * 1.2, .8), l: V(P.x, surf(P.x, P.z) + .8, P.z), to: c, path: p, v: 17, fov: 48 }); let h = 0; t = 0; await this.until(dt => { t += dt; if (!c.crashing && !h) { c.thr = 1; c.ai.steerTo(P.x, P.z); if (D2(c.pos.x, c.pos.z, P.x, P.z) < 3.3) { h = 1; G.stage.slow(.24, 1.5); } } else { c.thr = 0; c.brk = 1; } return t > 3.8; }); halt(c); this.freeCop(c); return;
    }
  },
  /* ---------- м6: молния бьёт в подстанцию, район гаснет ---------- */
  async dark6() {
    const G = this.G; if (G.g.night < .35) return; const y = G.hero.yaw + .5, x = G.eye.x + Math.sin(y) * 150, z = G.eye.z + Math.cos(y) * 150; if (this.cine()) G.stage.shot('drone', 4.4, { pilot: G.hero.speedAll() > 3 ? 1 : 0, h: 9 }); this.fw(async () => { await this.wait(.7); G.lightning(x, z); await this.wait(.15); await this.blackout(4.5); }); await this.wait(4.2);
  },
  /* ---------- м7: взгляд в зеркало ---------- */
  async mirror7(c, p) { const G = this.G; if (!this.cine() || G.stage.sh) return; G.stage.shot('face', 2.7, { car: c, path: p, v: Math.max(8, G.hero.speedAll()) }); await this.wait(2.7); G.ui.toast('Батя глянул в зеркало. Не прижимайся', 3); },
  /* ---------- м8, м11: состав впритирку за бампером ---------- */
  kiss(p, sx, F) { const G = this.G, H = G.hero; if (H.speedAll() < 16) { const w = p(F.s); this.roll(H, H.pos.x, H.pos.z, w.yaw, 17); } const v = Math.max(18, H.speedAll()), eta = (sx - F.s) / v; G.stage.shot('still', 4.3, { p: this.aside(p, sx + 13, 4.6, .55), l: this.aside(p, sx - 8, 0, .8), to: H, path: p, v, fov: 52 }); this.fw(async () => { await this.until(() => sx - F.s < 9); G.stage.slow(.30, 1.7); G.snd.trainHorn?.(1.1); }); return eta; },
  /* ---------- м9: молния валит дерево на дорогу ---------- */
  async tree9(c) {
    const G = this.G, T = W.tset; if (!T) return 0; const T9 = o => W.treeT[o.k][o.v].H, E = G.eye, f = G.pl.car?.fwd || V(0, 0, 1); let b = null, m = 1e9; for (const o of T) o.m.forEach((a, i) => { if (!a) return; const dx = a[0] - E.x, dz = a[2] - E.z, d = Math.hypot(dx, dz); if (d > 85 || d < 24 || a[3] < .7) return; const n = nearest(a[0], a[2], true); if (!n || n.d < 4.6 || n.d > Math.min(12, T9(o) * a[3] - 1.5)) return; const k = (dx * f.x + dz * f.z) / d, w = d + (1 - k) * 70 + (o.k === 'spruce' ? 0 : 12); if (w < m) { for (let q = 1; q < n.d; q += .8) if (!free(lerp(a[0], n.x, q / n.d), lerp(a[2], n.z, q / n.d), .3)) return; /* забор или стена между деревом и дорогой */ m = w; b = { o, i, a, n }; } }); if (!b) return 0;
    const { o, i, a, n } = b, [x, y, z, s, yw] = a, H = W.treeT[o.k][o.v].H * s, g = new THREE.Group(), r = new THREE.Group(), m4 = new THREE.Matrix4().compose(V(0, 0, 0), new THREE.Quaternion().setFromAxisAngle(V(0, 1, 0), yw), V(s, s, s)), nil = new THREE.Matrix4().makeScale(0, 0, 0); for (const [geo, mat, dep] of (q => q.hi || q.lo)(W.grove.K.find(q => q.k === o.k && q.v === o.v))) { const k = new THREE.InstancedMesh(geo, mat, 1); k.setMatrixAt(0, m4); k.castShadow = true; if (dep) k.customDepthMaterial = dep; k.frustumCulled = false; r.add(k); } W.grove.hide(o, i); if (o.far) { o.far.setMatrixAt(i, nil); o.far.instanceMatrix.needsUpdate = true; } o.m[i] = null; g.add(r); g.position.set(x, y, z); query(x, z, .6, q => { if (q.tree && D2(q.x, q.z, x, z) < .3) q.on = false; });
    const dx = (n.x - x) / n.d, dz = (n.z - z) / n.d, ax = V(dz, 0, -dx), P = G.prop(g, []); if (this.cine()) { /* камера на дороге: дерево ложится прямо перед ней */ const c0 = [1, -1].map(q => V(n.x + n.ux * 12.5 * q + dx * 1.7, 0, n.z + n.uz * 12.5 * q + dz * 1.7)).sort((A, B) => D2(B.x, B.z, E.x, E.z) - D2(A.x, A.z, E.x, E.z)), u = c0.find(q => free(q.x, q.z, .5)) || c0[0]; u.y = surf(u.x, u.z) + 1.0; G.stage.shot('still', 4.6, { p: u, l: V(x + dx * 1.5, y + H * .42, z + dz * 1.5), to: { pos: V(x + dx * n.d * .5, y + H * .27, z + dz * n.d * .5), ly: 0 }, fov: 58, v: 9 }); } await this.wait(.4); G.lightning(x, z); this.bt9 = 1; this.fw(() => this.blackout(5)); G.stage.explode(x, y + 1.4, z, .4, { burn: 0, dmg: 0 }); G.stage.slow(.6, .7);
    let th = .03, w = .30; const E9 = PI / 2 - .10; await this.until(dt => { w += Math.sin(th) * 3.4 * dt; th += w * dt; if (th > E9) { th = E9; if (w > .5) { G.snd.crash(13, 1); G.shake(.09); for (let k = 0; k < 26; k++) { const l = rnd(.2, 1) * H; G.fx.dust(x + dx * l + rnd(-1.4, 1.4), y + .5, z + dz * l + rnd(-1.4, 1.4)); } } w = w > .5 ? -w * .16 : 0; if (!w) return true; } r.quaternion.setFromAxisAngle(ax, th); return false; }); r.quaternion.setFromAxisAngle(ax, E9);
    const l = Math.max(1.6, Math.min(H * .7, n.d - .6)), q = addBox(x + dx * l / 2, z + dz * l / 2, .24 * s, l / 2, Math.atan2(dx, dz), y - .3, y + .85); P.col.push(q); void c; return 1;
  },
  /* ---------- м10: доска срывается с моста ---------- */
  plank10(b, x, z) { const G = this.G, m = new THREE.Mesh(new THREE.BoxGeometry(.24, .07, 1.7), new THREE.MeshStandardMaterial({ map: W.mats?.plank?.map || null, color: '#7d6650', roughness: 1 })), sx = b.uz, sz = -b.ux; m.rotation.order = 'YXZ'; m.rotation.y = Math.atan2(sx, sz); m.position.set(x + sx * 1.75 + b.ux * .75, surf(x, z, 99) + .05, z + sz * 1.75 + b.uz * .75); m.castShadow = true; G.prop(m); return m; },
  async fall10(m, b) {
    const G = this.G, h = G.pl.h, y0 = m.position.y, sx = b.uz, sz = -b.ux, X = m.position.x + sx * 1.1, Z = m.position.z + sz * 1.1, wet = depth(X, Z) > .1, wy = Math.min(surf(X, Z), y0 - 1.2) + .06, C = V(m.position.x + sx * 3.4 + b.ux * 3.6, y0 - .35, m.position.z + sz * 3.4 + b.uz * 3.6), fly = clamp((y0 - wy) / 4, .5, 1); let v = 0, w = 0, st = 0, f = 0;
    await this.film(3.8, (k, t, cam, dt) => {
      const sl = t > .5 && !st ? .5 : 1; dt *= sl; cam.position.set(C.x + Math.sin(t * 1.9) * .05, C.y + .35 + k * .3, C.z); if (t > .45 && !f) { f = 1; G.snd.crash(4, .5); h.play('hit'); G.shake(.05); for (let i = 0; i < 8; i++) G.fx.dust(m.position.x, y0, m.position.z); }
      if (f && !st) { v += 9.81 * dt; w = Math.min(3, w + dt * 5); m.position.y -= v * dt; m.position.x += sx * dt * .9; m.position.z += sz * dt * .9; m.rotation.x += w * dt; if (m.position.y < wy) { st = 1; m.position.y = wy; if (wet) { m.visible = false; G.snd.burst?.(G.snd.nb, 'bandpass', 900, .8, .3, .5, { f2: 300 }); } else { m.rotation.x = PI + .06; G.snd.crash(3, .35); } for (let i = 0; i < 14; i++) G.fx.dust(m.position.x + rnd(-.6, .6), wy + .1, m.position.z + rnd(-.6, .6)); } }
      const q = clamp((t - .75) / .5) * (1 - clamp((t - 1.5 - fly) / .6)), e = q * q * (3 - 2 * q); G.look.set(lerp(h.pos.x, m.position.x, e), lerp(h.pos.y + 1.05, m.position.y, e), lerp(h.pos.z, m.position.z, e)); G.fov = 46;
    }); if (wet) m.visible = false; G.ui.toast('Доски гнилые. Под ноги смотри', 3);
  }
};
