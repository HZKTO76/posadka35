// Столкновения города. Упоры строятся из тех же коробок, балок и труб, из которых собрана картинка (Builder.rec), поэтому совпадают с ней;
// здесь же ломающиеся предметы, обломки, поезд и шлагбаум как подвижные упоры.
import * as THREE from 'three';
import { V, clamp, lerp, PI } from './util.js';
import { W, height, addBox, addCirc, query, surf, surf0 } from './world.js';
import { pose, push1, fresh, touch } from './col.js';

/* ---------- точные упоры по модели ---------- */
const SOFT = new Set(['twig', 'weed', 'needle', 'wire', 'mark', 'road', 'dirt', 'water', 'pile', 'lamp', 'cone', 'gras', 'bump', 'ballast']); // сквозь это проходят: ветки, полотно, вода, грядки
const TOL = .09, LOW = .33, HEAD = 2.3;
export function solid(rec) {
  W.film = 0; W.smash = smash; const T0 = performance.now(), st = W.solid = { rec: rec.length, add: 0, low: 0, hi: 0, gen: 0 };
  for (const e of W.ex) e.length < 6 ? addCirc(...e, { a: 1, tree: 1 }) : addBox(...e); W.ex.length = 0;
  for (const b of W.brks) if (b.fx) { const o = b.col, y = b.fx.yaw; if (b.fx.h) { b.c2 = addBox(o.x - o.s * .27, o.z - o.c * .27, o.hx, .04, b.yaw, o.y1, o.y0 + 1, { a: 1, thin: 1, brk: b }); continue; } o.gen = 1; b.col = addBox(o.x, o.z, o.hx, o.hz, y, o.y0, o.y1, { a: 1, brk: b }); }
  const ramp = (W.plat || []).filter(p => p.soft), near = [], P = []; let cx = 0, cz = 0;
  const cover = (x, z, y0, y1) => { for (const o of near) { if (o.y0 > y0 + .25 || o.y1 < y1 - .12) continue; const dx = x - o.x, dz = z - o.z; if (o.t ? Math.hypot(dx, dz) < o.r + TOL : Math.abs(dx * o.c - dz * o.s) < o.hx + TOL && Math.abs(dx * o.s + dz * o.c) < o.hz + TOL) return true; } return false; };
  const gather = (x, z, R) => { near.length = 0; cx = x; cz = z; query(x, z, R + .2, o => { const r = R + .2 + (o.t ? o.r : o.hx + o.hz); if (Math.abs(o.x - x) < r && Math.abs(o.z - z) < r) near.push(o); }); };
  // решить, нужен ли упор, и поставить
  let tag; const put = (x, z, hx, hz, c, s, y0, y1, r, mat) => {
    const g = surf0(x, z, y0 + .45), a = y0 - g, b = y1 - g; if (b < .1 || a > 8) return; for (const p of ramp) { const dx = x - p.x, dz = z - p.z; if (y1 < p.y + .35 && Math.abs(dx * p.c - dz * p.s) < p.hx + 5.2 && Math.abs(dx * p.s + dz * p.c) < p.hz + .1) return; } /* настил и съезды переезда — это дорога */ const R = r || Math.hypot(hx, hz), big = r ? r * 2 : 2 * Math.max(hx, hz), thin = r ? r * 2 : 2 * Math.min(hx, hz);
    if (a > HEAD && (big < 1 || big * Math.max(thin, y1 - y0) < 1)) return; if (big < .06) return; const lo = Math.max(y0, g + .05), hi = Math.min(y1, Math.max(g + HEAD, y0 + .3)); gather(x, z, R);
    if (r) { let k = 1; for (const [u, v] of [[r, 0], [-r, 0], [0, r], [0, -r]]) if (!cover(x + u, z + v, lo, hi)) { k = 0; break; } if (k) return; }
    else { let k = 1; const n = Math.max(1, Math.ceil(hx * 2 / 1.1)), m = Math.max(1, Math.ceil(hz * 2 / 1.1)); for (let i = 0; i <= n && k; i++) for (let j = 0; j <= m; j++) { const u = (i / n * 2 - 1) * hx, v = (j / m * 2 - 1) * hz; if (!cover(x + u * c + v * s, z - u * s + v * c, lo, hi)) { k = 0; break; } } if (k) return; }
    const o = { a: 1, mat }; if (tag) o.tag = tag; if (b <= LOW) { o.low = 1; st.low++; } else if (a > HEAD) { o.hi = 1; st.hi++; } st.add++;
    if (r) addCirc(x, z, r, y0, y1, o); else { hx = Math.max(hx, .025); hz = Math.max(hz, .025); if (Math.min(hx, hz) < .08) o.thin = 1; addBox(x, z, hx, hz, Math.atan2(s, c), y0, y1, o); }
  };
  const seg = (A, B, w, h, mat) => { // балка или труба между точками; наклонная — по кускам
    const dx = B[0] - A[0], dy = B[1] - A[1], dz = B[2] - A[2], L = Math.hypot(dx, dz); if (L < .12 || Math.abs(dy) > L * 6) { const q = Math.max(w, .03) / 2; put((A[0] + B[0]) / 2, (A[2] + B[2]) / 2, q + L / 2, q, L > .01 ? dx / L : 1, L > .01 ? -dz / L : 0, Math.min(A[1], B[1]), Math.max(A[1], B[1]), 0, mat); return; }
    const n = clamp(Math.ceil(Math.abs(dy) / .45), 1, 24); for (let i = 0; i < n; i++) { const t = (i + .5) / n, y = A[1] + dy * t, q = Math.abs(dy) / n / 2 + h / 2; put(A[0] + dx * t, A[2] + dz * t, L / n / 2, w / 2, dx / L, -dz / L, y - q, y + q, 0, mat); }
  };
  // крупное раньше мелкого: мелочь внутри крупного не дублируется
  const size = q => q[0] === 0 ? q[5] * q[7] * q[6] : q[0] === 1 ? q[5] ** 2 * q[7] : q[0] === 2 ? -1 : 0; rec.sort((a, b) => size(b) - size(a));
  for (const q of rec) {
    const k = q[0], mat = q[1]; if (SOFT.has(mat)) continue; tag = q.tag;
    if (k === 0) { const [, , x, y, z, hx, sy, hz, c, s, f] = q, side = /[fblr]/.test(f); put(x, z, hx, hz, c, s, side ? y : y + sy - .04, y + sy, 0, mat); }
    else if (k === 1) { const [, , x, y, z, r0, r1, h] = q; if (Math.max(r0, r1) < .03 || h < .02) continue; const g = height(x, z); if (h > 1.2 && Math.abs(r0 - r1) > .25) { const n = Math.min(12, Math.ceil(h / .6)); for (let i = 0; i < n; i++) put(x, z, 0, 0, 1, 0, y + h * i / n, y + h * (i + 1) / n, lerp(r0, r1, (i + .5) / n), mat); } else put(x, z, 0, 0, 1, 0, y, y + h, lerp(r0, r1, clamp((g + 1 - y) / h)), mat); }
    else if (k === 3) seg(q[2], q[3], q[4], q[5], mat);
    else { const p = q[2], ny = Math.abs(q[3]); let y0 = 1e9, y1 = -1e9; for (const a of p) { y0 = Math.min(y0, a[1]); y1 = Math.max(y1, a[1]); } if (y0 - height(p[0][0], p[0][2]) > HEAD) continue; if (ny < .5) { // щит, стена
        let A = p[0], B = p[1], m = -1; for (let i = 0; i < 4; i++) for (let j = i + 1; j < 4; j++) { const d = Math.hypot(p[i][0] - p[j][0], p[i][2] - p[j][2]); if (d > m) { m = d; A = p[i]; B = p[j]; } } if (m < .05) continue; put((A[0] + B[0]) / 2, (A[2] + B[2]) / 2, m / 2, .03, (B[0] - A[0]) / m, -(B[2] - A[2]) / m, y0, y1, 0, mat); }
      else { // плита, скат: по кускам вдоль самой длинной стороны
        const e = [[p[0], p[1], p[3], p[2]], [p[1], p[2], p[0], p[3]]], L = e.map(([a, b]) => Math.hypot(a[0] - b[0], a[2] - b[2])), dy = e.map(([a, b]) => Math.abs(a[1] - b[1])), i = dy[0] > dy[1] ? 0 : 1, [a, b, c, d] = e[i]; if (Math.min(...L) < .1) continue; const n = clamp(Math.ceil(dy[i] / .3), 1, 12), W2 = L[1 - i] / 2, ux = (b[0] - a[0]) / L[i], uz = (b[2] - a[2]) / L[i]; for (let j = 0; j < n; j++) { const t = (j + .5) / n, m = [0, 1, 2].map(k2 => (lerp(a[k2], b[k2], t) + lerp(c[k2], d[k2], t)) / 2); put(m[0], m[2], L[i] / n / 2, W2, ux, -uz, m[1] - dy[i] / n / 2 - .04, m[1] + dy[i] / n / 2, 0, mat); } }
    }
  }
  st.ms = Math.round(performance.now() - T0); W.film = 1; rec.length = 0; void P; void cx; void cz; return st;
}

/* ---------- ломающиеся предметы ---------- */
export function smash(f) {
  if (f.k === 'arm') return f.mv.cut(f); if (!f.col.on) return false; f.col.on = false; if (f.c2) f.c2.on = false; if (f.be) W.benches.splice(W.benches.indexOf(f.be), 1); W.debris?.make(f);
  for (const { b, v, n } of f.g) { const p = b.mesh.geometry.attributes.position; for (let i = 0; i < n; i++) p.setXYZ(v + i, 0, -50, 0); p.addUpdateRange(v * 3, n * 3); p.needsUpdate = true; } if (f.sign) f.sign.visible = false; return true;
}
const Q1 = new THREE.Quaternion(), a1 = V(), a2 = V(), a3 = V(), UP = V(0, 1, 0);
// обломки: простые твёрдые тела-коробки, остаются лежать, машина их расталкивает
export class Debris {
  constructor(G) { this.G = G; this.l = []; this.max = G.q.fx ? 60 : G.q.ms ? 40 : 24; W.debris = this; }
  // кусок общего меша → отдельный меш с началом в центре предмета
  cut(f) {
    const c = Math.cos(f.yaw), s = Math.sin(f.yaw), P = [], B = new THREE.Box3(); for (const { b, v, n, i, ni, A: K, o: O } of f.g) { const S = b.mesh.geometry, g = new THREE.BufferGeometry(); for (const k in S.attributes) { const a = S.attributes[k], q = K?.[k], z = q ? (k === 'normal' ? 3 : a.itemSize) : a.itemSize; g.setAttribute(k, new THREE.BufferAttribute(q ? q.slice(O * z, (O + n) * z) : a.array.slice(v * z, (v + n) * z), z)); } const p = g.attributes.position, m = g.attributes.normal; for (let j = 0; j < n; j++) { const x = p.getX(j) - f.x, z = p.getZ(j) - f.z, nx = m.getX(j), nz = m.getZ(j); p.setXYZ(j, x * c - z * s, p.getY(j) - f.y, x * s + z * c); m.setXYZ(j, nx * c - nz * s, m.getY(j), nx * s + nz * c); B.expandByPoint(a1.fromBufferAttribute(p, j)); } g.setIndex([...S.index.array.slice(i, i + ni)].map(q => q - v)); P.push(new THREE.Mesh(g, b.mesh.material)); }
    if (f.sign) { const m = f.sign.clone(); m.visible = true; m.matrixAutoUpdate = true; const x = m.position.x - f.x, z = m.position.z - f.z; m.position.set(x * c - z * s, m.position.y - f.y, x * s + z * c); m.rotation.y -= f.yaw; P.push(m); B.expandByPoint(a1.set(.3, m.position.y + .3, .05)); }
    if (f.k !== 'fence') return [[P, B]]; // щит забора ломается на три куска
    const src = P[0], out = [], A = src.geometry.attributes; for (let q = 0; q < 3; q++) { const u0 = q / 3, u1 = (q + 1) / 3, g = new THREE.BufferGeometry(), b = new THREE.Box3(); for (const k in A) { const a = A[k], z = a.itemSize, o = new Float32Array(4 * z); for (let e = 0; e < z; e++) { const L = (i, j, u) => lerp(a.array[i * z + e], a.array[j * z + e], u); o[e] = L(0, 1, u0); o[z + e] = L(0, 1, u1); o[2 * z + e] = L(3, 2, u1); o[3 * z + e] = L(3, 2, u0); } g.setAttribute(k, new THREE.BufferAttribute(o, z)); } g.setIndex([0, 1, 2, 0, 2, 3]); for (let i = 0; i < 4; i++) b.expandByPoint(a1.fromBufferAttribute(g.attributes.position, i)); out.push([[new THREE.Mesh(g, src.material)], b]); } return out;
  }
  add(ms, B, f, h, m) { // ms — меши в осях предмета, B — их габарит
    const g = new THREE.Group(), C = B.getCenter(V()), S = B.getSize(V()).multiplyScalar(.5), y = f.yaw; for (const o of ms) { o.position.sub(C); o.castShadow = o.receiveShadow = true; g.add(o); } this.G.scene.add(g); const c = Math.cos(y), s = Math.sin(y), b = { g, p: g.position, q: g.quaternion, v: V(), w: V(), hx: Math.max(S.x, .02), hy: Math.max(S.y, .02), hz: Math.max(S.z, .02), m, s: 0, on: 1, k: f.k, gy: 0, n: 0 }; b.R = Math.hypot(b.hx, b.hy, b.hz); b.r = Math.max(.08, Math.min(b.hx, b.hy, b.hz)); b.p.set(f.x + C.x * c + C.z * s, f.y + C.y, f.z - C.x * s + C.z * c); b.q.setFromAxisAngle(UP, y); const r = Math.random, kv = .55 + r() * .4; b.v.set(h.vx * kv + (r() - .5) * 1.5, .8 + r() * 1.2 + Math.min(3, h.v * .12), h.vz * kv + (r() - .5) * 1.5); b.w.set((r() - .5) * 5, (r() - .5) * 5, (r() - .5) * 5).add(a1.set(h.vz, 0, -h.vx).multiplyScalar(Math.min(.5, .4 / b.R))); this.l.push(b);
    if (this.l.length > this.max) { const e = this.G.eye; let k = 0, d = -1; this.l.forEach((q, i) => { const D = (q.p.x - e.x) ** 2 + (q.p.z - e.z) ** 2; if (D > d && i < this.l.length - 4) { d = D; k = i; } }); this.drop(k); } return b;
  }
  drop(k) { const b = this.l.splice(k, 1)[0]; b.g.removeFromParent(); b.g.traverse(o => { if (o.geometry && !o.keepG) o.geometry.dispose(); }); }
  make(f) { const h = f.hit || { vx: 0, vz: 0, v: 0 }, C = this.cut(f), m = (f.m || 24) / C.length; for (const [ms, B] of C) this.add(ms, B, f, h, m); }
  tick(h) {
    const G = this.G; for (const b of this.l) {
      let near = 0; if ((b.n++ & 1) === 0) for (const c of G.cars) { if (c.off_ || c.kin && 0) continue; const dx = b.p.x - c.pos.x, dz = b.p.z - c.pos.z; if (Math.abs(dx) > 3.4 || Math.abs(dz) > 3.4 || b.p.y > c.pos.y + 1.6 || !b.on && Math.abs(c.v.x) + Math.abs(c.v.z) < .3) continue; const top = b.p.y + (b.on ? b.R * .5 : Math.abs(a1.set(b.hx, 0, 0).applyQuaternion(b.q).y) + Math.abs(a1.set(0, b.hy, 0).applyQuaternion(b.q).y) + Math.abs(a1.set(0, 0, b.hz).applyQuaternion(b.q).y)); if (top < c.y + .17) continue; const rr = Math.min(.45, b.R * .6); fresh(); const C = []; if (!touch(pose(c), { t: 1, x: b.p.x, z: b.p.z, r: rr, y0: b.p.y - .05, y1: top }, c.pos.x, c.pos.z, C)) continue; near = 1; const q = C[0], nx = -q.nx, nz = -q.nz, vx = c.v.x + c.w.y * (q.z - c.pos.z), vz = c.v.z - c.w.y * (q.x - c.pos.x), vn = (b.v.x - vx) * nx + (b.v.z - vz) * nz; if (vn < 0) { const j = -vn * 1.15; b.v.x += nx * j; b.v.z += nz * j; b.v.y += Math.min(1.2, j * .12); b.w.x += nz * j * .8; b.w.z -= nx * j * .8; const k = b.m / (c.T.m + b.m) * j; c.v.x -= nx * k; c.v.z -= nz * k; } const d = Math.min(q.d, .06); b.p.x += nx * d; b.p.z += nz * d; b.on = 1; b.s = 0; }
      if (!b.on) continue; if (b.t === undefined || (b.t++ & 3) === 0) { b.t = b.t || 1; b.gy = surf(b.p.x, b.p.z, b.p.y + .45); } b.v.y -= 9.81 * h; b.p.addScaledVector(b.v, h); const w = b.w.length(); if (w > 1e-4) { b.q.premultiply(Q1.setFromAxisAngle(a1.copy(b.w).divideScalar(w), w * h)).normalize(); }
      const I = b.m * b.R * b.R * .3; let hit = 0; for (let i = 0; i < 8; i++) { a1.set(i & 1 ? b.hx : -b.hx, i & 2 ? b.hy : -b.hy, i & 4 ? b.hz : -b.hz).applyQuaternion(b.q); const pen = b.gy + .012 - b.p.y - a1.y; if (pen <= 0) continue; hit++; a2.crossVectors(b.w, a1).add(b.v); const vn = a2.y, rn2 = a1.x * a1.x + a1.z * a1.z; if (vn < 0) { const j = -vn * (vn < -1 ? 1.25 : 1) / (1 / b.m + rn2 / I); b.v.y += j / b.m; b.w.addScaledVector(a3.set(-a1.z, 0, a1.x), j / I); const vt = Math.hypot(a2.x, a2.z) + 1e-6, f = Math.min(.55 * j, vt * b.m * .3) / vt; a2.set(-a2.x * f, 0, -a2.z * f); b.v.addScaledVector(a2, 1 / b.m); b.w.addScaledVector(a3.crossVectors(a1, a2), 1 / I); } b.p.y += Math.min(pen * .3, .02); }
      if (hit) { b.v.multiplyScalar(1 - 1.2 * h); b.w.multiplyScalar(1 - 3.5 * h); } if ((b.n & 1) && b.v.x * b.v.x + b.v.z * b.v.z > .3) { const x = b.p.x, z = b.p.z, o = push1(b.p, Math.min(.3, b.r + .06), b.p.y - .2, .4); if (o) { const nx = b.p.x - x, nz = b.p.z - z, l = Math.hypot(nx, nz) || 1, vn = (b.v.x * nx + b.v.z * nz) / l; if (vn < 0) { b.v.x -= nx / l * vn * 1.3; b.v.z -= nz / l * vn * 1.3; } } }
      if (b.p.y < b.gy - 3) b.p.y = b.gy + b.r; b.s = b.v.lengthSq() < .05 && b.w.lengthSq() < .25 && hit && !near ? b.s + h : 0; if (b.s > .35) { b.on = 0; b.v.set(0, 0, 0); b.w.set(0, 0, 0); }
    }
  }
}

/* ---------- поезд и шлагбаум ---------- */
const HL = { 18: 8.25, 12.8: 5.7, 15: 6.7, 15.2: 6.9 };
export class Movers {
  constructor(G) { this.G = G; const T = this.T = G.train, mk = o => { const q = { t: 0, x: 0, z: 0, hx: 1, hz: 1, c: 1, s: 0, y0: 0, y1: 0, on: false, q: 0, R: 9, move: 1, vx: 0, vz: 0, X0: 0, Z0: 0, X1: 0, Z1: 0, ...o }; W.dyn.push(q); return q; }; W.dyn.length = 0; this.tr = T.cars.map((c, i) => mk({ hx: 1.5, hz: HL[T.L[i]] || T.L[i] / 2 - .7, train: 1, w: c }));
    this.arms = W.crossing.arms.map((a, j) => { const q = { a, j, cut: 0, s: [] }; q.b = { k: 'arm', u: 2.6, m: 9, q, mv: this, x: a.arm.position.x, z: a.arm.position.z }; for (let i = 0; i < 4; i++) q.s.push(mk({ hx: 1, hz: .06, R: 1.3, i, brk: q.b })); return q; }); }
  frame(dt) { // положения на конец кадра и скорость
    for (const o of this.tr) { const c = o.w, on = this.T.g.visible && c.visible, x = c.position.x, z = c.position.z; o.c = Math.cos(c.rotation.y); o.s = Math.sin(c.rotation.y); o.y0 = c.position.y; o.y1 = o.y0 + 4.2; if (on && o.on && Math.hypot(x - o.X1, z - o.Z1) < 4) { o.X0 = o.X1; o.Z0 = o.Z1; o.vx = (x - o.X0) / dt; o.vz = (z - o.Z0) / dt; } else { o.X0 = x; o.Z0 = z; o.vx = o.vz = 0; } o.X1 = x; o.Z1 = z; o.on = on; o.x = o.X0; o.z = o.Z0; }
    for (const q of this.arms) { const { arm } = q.a, a = arm.rotation.z, y = arm.rotation.y, c = Math.cos(y), s = Math.sin(y), ca = Math.cos(a), sa = Math.sin(a), p = arm.position; if (q.cut > 0 && (q.cut -= dt) <= 0) { if (this.G.sees(p.x, p.z, 120)) q.cut = 2; else arm.visible = true; } for (const o of q.s) { const t = 1 + o.i * 2; o.x = p.x + c * ca * t; o.z = p.z - s * ca * t; o.c = c; o.s = s; o.hx = Math.max(.06, ca); const h = p.y + sa * t; o.y0 = h - .05 - Math.abs(sa); o.y1 = h + .05 + Math.abs(sa); o.on = arm.visible && o.y0 < p.y + 2.2; } }
  }
  tick(f) { for (const o of this.tr) if (o.on) { o.x = lerp(o.X0, o.X1, f); o.z = lerp(o.Z0, o.Z1, f); } }
  cut(b) { // стрелу снесло: три куска летят, через минуту стрелу вешают заново
    const q = b.q, arm = q.a.arm; if (q.cut > 0) return false; q.cut = 60; arm.visible = false; for (const o of q.s) o.on = false; const h = b.hit || { vx: 0, vz: 0, v: 0 }, D = W.debris; if (!D) return true; for (const [i, j] of [[0, 3], [3, 6], [6, 8]]) { const ms = arm.children.slice(i, j).map(m => { const o = new THREE.Mesh(m.geometry, m.material); o.keepG = 1; o.position.copy(m.position); return o; }), B = new THREE.Box3(V(i, -.05, -.05), V(j, .05, .05)), e = D.add(ms, B, { x: arm.position.x, y: arm.position.y, z: arm.position.z, yaw: arm.rotation.y, k: 'arm' }, h, 4); void e; } return true; }
}
void PI; void clamp;
