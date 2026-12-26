// Роща: каждое дерево само выбирает подробность по расстоянию, за спиной не рисуется вовсе.
// Вдали стоят плоские копии целым кварталом, вблизи — сетки из общих буферов. Для теней свои наборы: ближний и дальний
import * as THREE from 'three';
const M4 = new THREE.Matrix4(), F = new Float32Array(24), BX = 130;
class Set1 { // набор одинаковых деревьев: стволы и ветки берут матрицы из одного буфера
  constructor(root, parts, n, o = {}) { this.a = new THREE.InstancedBufferAttribute(new Float32Array(n * 16), 16); this.a.setUsage(THREE.DynamicDrawUsage); this.n = 0; this.root = root; this.m = parts.map(([geo, mat, dep]) => { const m = new THREE.InstancedMesh(geo, mat, 1); m.instanceMatrix = this.a; m.frustumCulled = false; m.matrixAutoUpdate = false; m.castShadow = !!o.cast; m.receiveShadow = false; m.visible = false; m.count = 0; if (dep) m.customDepthMaterial = dep; if (o.o) m._o = o.o; root.add(m); return m; }); }
  put(T, i) { let A = this.a.array; const q = this.n++ * 16; if (q + 16 > A.length) { const B = new Float32Array(A.length * 2); B.set(A); const a = new THREE.InstancedBufferAttribute(B, 16); a.setUsage(THREE.DynamicDrawUsage); for (const m of this.m) { m.dispose(); m.instanceMatrix = a; } this.a = a; A = B; } const s = T[i + 3], c = T[i + 4], n = T[i + 5]; A[q] = c; A[q + 1] = 0; A[q + 2] = -n; A[q + 3] = 0; A[q + 4] = 0; A[q + 5] = s; A[q + 6] = 0; A[q + 7] = 0; A[q + 8] = n; A[q + 9] = 0; A[q + 10] = c; A[q + 11] = 0; A[q + 12] = T[i]; A[q + 13] = T[i + 1]; A[q + 14] = T[i + 2]; A[q + 15] = 1; }
  done(on = true) { for (const m of this.m) { m.count = this.n; m.visible = on && this.n > 0; } if (this.n) { this.a.clearUpdateRanges(); this.a.addUpdateRange(0, this.n * 16); this.a.needsUpdate = true; } }
  show(v) { for (const m of this.m) m.visible = v && this.n > 0; }
}
export class Grove {
  // K — по виду дерева: { hi, lo, imp: части [геометрия, материал, материал тени], H, R }; q — качество
  constructor(K, sets, chunks, q) {
    this.K = K; this.q = q; this.root = new THREE.Group(); this.root.matrixAutoUpdate = false; this.d0 = q.ultra ? 80 : q.fx ? 62 : 0; this.d1 = q.ultra ? 230 : q.fx ? 180 : q.ms ? 120 : 78; this.C = []; this.key = new Map(); this.sh = [null, null]; this.p = [1e9, 0, 0, 0, 0, 0, 0]; this.sc = [new THREE.Vector4(1e9), new THREE.Vector4(1e9)]; this.D0 = new THREE.Vector3(); this.D1 = new THREE.Vector3();
    const by = new Map(); for (const o of sets) { let c = by.get(o.ck); if (!c) by.set(o.ck, c = []); c.push(o); } for (const [ck, os] of by) { const n = os.reduce((a, o) => a + o.m.length, 0), T = new Float32Array(n * 7), ch = chunks.get(ck); let i = 0, y0 = 1e9, y1 = -1e9; for (const o of os) { o.gi = i; const v = K.findIndex(k => k.k === o.k && k.v === o.v); for (const [x, y, z, s, a] of o.m) { T.set([x, y, z, s, Math.cos(a) * s, Math.sin(a) * s, v], i); y0 = Math.min(y0, y); y1 = Math.max(y1, y + 17 * s); i += 7; } } const e = { ch, T, os, x: ch.x, z: ch.z, y: (y0 + y1) / 2, h: (y1 - y0) / 2 }; for (const o of os) o.gr = e; this.C.push(e); }
    const mk = (f, o) => K.map(k => k[f] ? new Set1(this.root, k[f], o.n, o) : null); this.L0 = mk('hi', { n: 64, o: 30 }); this.L1 = mk('lo', { n: 256, o: 31 }); this.L2 = mk('imp', { n: 256, o: 32 }); this.mkSh = () => K.map(k => new Set1(this.root, k.lo, 128, { cast: 1 }));
  }
  // отражению на кузове хватает плоских деревьев вокруг машины
  mirror(x, z) { const P = this.P ||= this.K.map(k => { const s = new Set1(this.root, k.imp, 96); for (const m of s.m) m.layers.set(5); return s; }); for (const s of P) s.n = 0; for (const c of this.C) { if (Math.abs(c.x - x) > 280 || Math.abs(c.z - z) > 280) continue; const T = c.T; for (let i = 0; i < T.length; i += 7) if (T[i + 3] && (T[i] - x) ** 2 + (T[i + 2] - z) ** 2 < 22500) P[T[i + 6]].put(T, i); } for (const s of P) s.done(); }
  hide(o, i) { o.gr.T[o.gi + i * 7 + 3] = 0; this.p[0] = 1e9; this.sc[0].x = this.sc[1].x = 1e9; }
  // камера: пересобираем, когда она заметно сдвинулась или повернулась; запас по краям кадра закрывает промежуток
  update(cam) {
    const e = cam.matrixWorld.elements, p = this.p, x = e[12], y = e[13], z = e[14], fv = cam.projectionMatrix.elements[5], sum = this.C.reduce((a, c) => a + (c.ch.n ? 1 : 0), 0); if (Math.abs(x - p[0]) + Math.abs(y - p[1]) + Math.abs(z - p[2]) < .8 && e[8] * p[3] + e[9] * p[4] + e[10] * p[5] > .9998 && Math.abs(fv - p[6]) < .02 && sum === this.sum) return; p[0] = x; p[1] = y; p[2] = z; p[3] = e[8]; p[4] = e[9]; p[5] = e[10]; p[6] = fv; this.sum = sum;
    M4.multiplyMatrices(cam.projectionMatrix, cam.matrixWorldInverse); const m = M4.elements; for (let i = 0; i < 4; i++) { const s = i & 1 ? -1 : 1, r = i >> 1; let a = m[3] + s * m[r], b = m[7] + s * m[4 + r], c = m[11] + s * m[8 + r], d = m[15] + s * m[12 + r]; const l = 1 / Math.hypot(a, b, c); F[i * 4] = a * l; F[i * 4 + 1] = b * l; F[i * 4 + 2] = c * l; F[i * 4 + 3] = d * l; }
    const { L0, L1, L2, K } = this, a0 = this.d0 * this.d0, a1 = this.d1 * this.d1; for (const L of [L0, L1, L2]) for (const s of L) if (s) s.n = 0;
    for (const c of this.C) { if (!c.ch.n) continue; let out = 0; for (let i = 0; i < 16; i += 4) if (F[i] * c.x + F[i + 1] * c.y + F[i + 2] * c.z + F[i + 3] < -(Math.abs(F[i]) + Math.abs(F[i + 2])) * (BX + 6) - Math.abs(F[i + 1]) * c.h - 6) { out = 1; break; } if (out) continue; const T = c.T;
      for (let i = 0; i < T.length; i += 7) { const s = T[i + 3]; if (!s) continue; const X = T[i], Z = T[i + 2], dx = X - x, dz = Z - z, d = dx * dx + dz * dz, v = T[i + 6], k = K[v], R = k.H * .56 * s + 1.5 + Math.sqrt(d) * .035, Y = T[i + 1] + k.H * .5 * s; if (F[0] * X + F[1] * Y + F[2] * Z + F[3] < -R || F[4] * X + F[5] * Y + F[6] * Z + F[7] < -R || F[8] * X + F[9] * Y + F[10] * Z + F[11] < -R || F[12] * X + F[13] * Y + F[14] * Z + F[15] < -R) continue; (d < a0 ? L0 : d < a1 ? L1 : L2)[v].put(T, i); } }
    for (const L of [L0, L1, L2]) for (const s of L) s?.done();
  }
  // тень: только деревья, чья тень попадает в карту
  shadow(sun, k, R, D) {
    const S = this.sh[k] ||= this.mkSh(), t = sun.target.position, q = this.sc[k], mg = k ? 6 : 5; if (Math.hypot(t.x - q.x, t.z - q.z, t.y - q.y) > mg - 1 || Math.abs(R - q.w) > 1 || D.distanceToSquared(this['D' + k]) > 1e-6 || k) { q.set(t.x, t.y, t.z, R); this['D' + k].copy(D); for (const s of S) s.n = 0; let ux = D.z, uz = -D.x; const l = Math.hypot(ux, uz) || 1; ux /= l; uz /= l; const wx = D.y * uz, wy = D.z * ux - D.x * uz, wz = -D.y * ux, Q = R * 1.02 + mg, K = this.K;
      for (const c of this.C) { const cx = c.x - t.x, cz = c.z - t.z, E = Q + 260; if (Math.abs(cx * ux + cz * uz) > E || Math.abs(cx * wx + (c.y - t.y) * wy + cz * wz) > E) continue; const T = c.T; for (let i = 0; i < T.length; i += 7) { const s = T[i + 3]; if (!s) continue; const v = T[i + 6], r = K[v].H * .56 * s, x = T[i] - t.x, y = T[i + 1] + K[v].H * .5 * s - t.y, z = T[i + 2] - t.z; if (Math.abs(x * ux + z * uz) > Q + r || Math.abs(x * wx + y * wy + z * wz) > Q + r) continue; S[v].put(T, i); } } for (const s of S) s.done(false); }
    for (const s of S) s.show(true); return S;
  }
}
