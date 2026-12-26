// Оторванные панели и осколки: падают, скользят, звенят и остаются лежать рядом с местом аварии
import * as THREE from 'three';
import { V, clamp, rnd } from './util.js';
import { surf } from './world.js';
const G = 9.81, a = V(), b = V(), c = V(), n = V(), q = new THREE.Quaternion();
export class Parts {
  constructor(GM) { this.G = GM; this.l = []; this.max = GM.q.fx ? 14 : 7; }
  // g — группа с геометрией вокруг центра; v — скорость, m — масса
  add(g, v, w, m = 9) {
    const B = new THREE.Box3(), P = []; for (const o of g.children) { o.geometry.computeBoundingBox(); B.union(o.geometry.boundingBox); const p = o.geometry.attributes.position, st = Math.max(1, p.count / 400 | 0); for (let i = 0; i < p.count; i += st) P.push(V(p.getX(i), p.getY(i), p.getZ(i))); }
    // опорные точки: крайние по двадцати шести направлениям
    const S = new Set(); for (let x = -1; x <= 1; x++) for (let y = -1; y <= 1; y++) for (let z = -1; z <= 1; z++) { if (!x && !y && !z) continue; let bst = null, m1 = -1e9; for (const k of P) { const d = k.x * x + k.y * y + k.z * z; if (d > m1) { m1 = d; bst = k; } } if (bst) S.add(bst); }
    const s = B.getSize(V()), I = V((s.y ** 2 + s.z ** 2) / 12 + .004, (s.x ** 2 + s.z ** 2) / 12 + .004, (s.x ** 2 + s.y ** 2) / 12 + .004); this.G.scene.add(g); const o = { g, p: g.position, Q: g.quaternion, v: v.clone(), w: w.clone(), I, pts: [...S], m, t: 0, still: 0, R: s.length() / 2 }; this.l.push(o); while (this.l.length > this.max) this.kill(this.l.shift()); return o;
  }
  kill(o) { o.g.removeFromParent(); for (const m of o.g.children) m.geometry.dispose(); }
  clear() { this.l.forEach(o => this.kill(o)); this.l = []; }
  update(dt) {
    const E = this.G.eye; for (let i = this.l.length - 1; i >= 0; i--) { const o = this.l[i]; o.t += dt; if (o.t > 40 && Math.abs(o.p.x - E.x) + Math.abs(o.p.z - E.z) > 170) { this.kill(o); this.l.splice(i, 1); continue; }
      // проезжающая машина толкает
      for (const k of this.G.cars) { if (k.off_ || k === o.own && o.t < .7) continue; const dx = o.p.x - k.pos.x, dz = o.p.z - k.pos.z, l = dx * k.fwd.x + dz * k.fwd.z, s = dx * k.fwd.z - dz * k.fwd.x; if (Math.abs(l) < k.T.L / 2 + .25 && Math.abs(s) < k.T.W / 2 + .2 && Math.abs(o.p.y - k.pos.y) < .5) { const sp = k.speedAll(); if (sp > 1.2) { o.still = 0; o.v.x += (k.v.x - o.v.x) * .25; o.v.z += (k.v.z - o.v.z) * .25; o.v.y = Math.min(2.4, o.v.y + sp * .03); o.w.x += rnd(-1, 1) * sp * .12; o.w.z += rnd(-1, 1) * sp * .12; if (!(o.sn > 0)) { o.sn = .35; this.G.snd?.play?.('clang', { v: clamp(sp / 18, .15, .6), x: o.p.x, z: o.p.z, R: 60, r: rnd(.9, 1.3) }); } } } }
      if (o.still > .5) continue; const N = dt > .02 ? 3 : 2, h = dt / N; for (let k = 0; k < N; k++) this.step(o, h); o.sn = (o.sn || 0) - dt; o.still = o.v.lengthSq() < .02 && o.w.lengthSq() < .06 ? o.still + dt : 0; }
  }
  step(o, h) {
    o.v.y -= G * h; o.v.multiplyScalar(1 - .10 * h * Math.min(o.v.length(), 20)); o.p.addScaledVector(o.v, h); const w = o.w.length(); if (w > 1e-5) o.Q.premultiply(q.setFromAxisAngle(a.copy(o.w).divideScalar(w), w * h)).normalize(); let dep = 0, hit = 0; const im = 1 / o.m;
    for (const P of o.pts) { a.copy(P).applyQuaternion(o.Q); const x = o.p.x + a.x, y = o.p.y + a.y, z = o.p.z + a.z; if (y > o.p.y + o.R) continue; const g = surf(x, z, y + .3) + .006, d = g - y; if (d <= 0) continue; dep = Math.max(dep, Math.min(d, .3)); n.set(0, 1, 0); c.crossVectors(o.w, a).add(o.v); const vn = c.y; if (vn >= 0) continue; const j = this.imp(o, a, n, im), J = -(1 + (vn < -1.2 ? .22 : 0)) * vn * j; this.push(o, a, n, J, im); hit = Math.max(hit, -vn); c.crossVectors(o.w, a).add(o.v); c.y = 0; const vt = c.length(); if (vt > 1e-3) { b.copy(c).divideScalar(-vt); const K = Math.min(.42 * J, vt * this.imp(o, a, b, im)); this.push(o, a, b, K, im); if (vt > 3 && Math.random() < h * 14) this.G.fx?.spark?.(x, g + .02, z, o.v.x * .4, o.v.z * .4, 2); } }
    if (dep) { o.p.y += dep * .55; o.w.multiplyScalar(1 - 1.6 * h); o.v.x *= 1 - .8 * h; o.v.z *= 1 - .8 * h; } if (hit > 1.4 && !(o.sn > 0)) { o.sn = .16; this.G.snd?.play?.(hit > 3 ? 'clang' : 'bump', { v: clamp(hit / 9, .1, .7), x: o.p.x, z: o.p.z, R: 60, r: rnd(.95, 1.35) }); }
  }
  // приведённая масса в точке r вдоль k
  imp(o, r, k, im) { const t = V().crossVectors(r, k).applyQuaternion(q.copy(o.Q).invert()); t.set(t.x / o.I.x, t.y / o.I.y, t.z / o.I.z).applyQuaternion(o.Q).multiplyScalar(im); return 1 / (im + t.cross(r).dot(k)); }
  push(o, r, k, J, im) { o.v.addScaledVector(k, J * im); const t = V().crossVectors(r, k).multiplyScalar(J * im).applyQuaternion(q.copy(o.Q).invert()); t.set(t.x / o.I.x, t.y / o.I.y, t.z / o.I.z).applyQuaternion(o.Q); o.w.add(t); }
}
