// Математика, шум, канвас-текстуры и сборщик статической геометрии
import * as THREE from 'three';
export const PI = Math.PI, TAU = PI * 2;
export const V = (x = 0, y = 0, z = 0) => new THREE.Vector3(x, y, z);
export const clamp = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v;
export const lerp = (a, b, t) => a + (b - a) * t;
export const sstep = (a, b, x) => { const t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); };
export const damp = (a, b, l, dt) => lerp(a, b, 1 - Math.exp(-l * dt));
export const angDiff = (a, b) => { let d = (b - a) % TAU; if (d > PI) d -= TAU; if (d < -PI) d += TAU; return d; };
export const dampAng = (a, b, l, dt) => a + angDiff(a, b) * (1 - Math.exp(-l * dt));
export const dist2 = (ax, az, bx, bz) => Math.hypot(ax - bx, az - bz);
export function RNG(seed) {
  let s = seed >>> 0;
  const f = () => { s = (s + 0x6D2B79F5) | 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  f.r = (a, b) => a + (b - a) * f(); f.i = (a, b) => Math.floor(f.r(a, b + 1)); f.pick = a => a[Math.floor(f() * a.length)]; f.chance = p => f() < p;
  return f;
}
export const rnd = (a = 1, b) => b === undefined ? Math.random() * a : a + Math.random() * (b - a);
export const pick = a => a[Math.floor(Math.random() * a.length)];
// ключевые кадры: k(t,[[0,0],[.3,1],[1,0]])
export function k(t, keys) {
  if (t <= keys[0][0]) return keys[0][1];
  for (let i = 1; i < keys.length; i++) if (t <= keys[i][0]) { const a = keys[i - 1], b = keys[i]; return lerp(a[1], b[1], sstep(a[0], b[0], t)); }
  return keys[keys.length - 1][1];
}

/* ---------- текстуры ---------- */
export function canvas(w, h = w) { const c = document.createElement('canvas'); c.width = w; c.height = h; return [c, c.getContext('2d', { willReadFrequently: true })]; }
export function toTex(c, srgb = true, rep = true) {
  const t = new THREE.CanvasTexture(c); if (srgb) t.colorSpace = THREE.SRGBColorSpace;
  if (rep) t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = 8; return t;
}
export function normalFrom(c, k = 2) {
  const w = c.width, h = c.height, s = c.getContext('2d').getImageData(0, 0, w, h).data, [o, g] = canvas(w, h), im = g.createImageData(w, h), d = im.data;
  const H = (x, y) => s[(((y + h) % h) * w + ((x + w) % w)) * 4] / 255;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const dx = (H(x - 1, y) - H(x + 1, y)) * k, dy = (H(x, y + 1) - H(x, y - 1)) * k, l = Math.hypot(dx, dy, 1), i = (y * w + x) * 4;
    d[i] = (dx / l * .5 + .5) * 255; d[i + 1] = (dy / l * .5 + .5) * 255; d[i + 2] = (1 / l * .5 + .5) * 255; d[i + 3] = 255;
  }
  g.putImageData(im, 0, 0); return toTex(o, false);
}
// бесшовный шум 256×256: R,G,B,A — независимые каналы fbm
export function noiseTex(size = 256) {
  const r = RNG(77), d = new Uint8Array(size * size * 4);
  for (let ch = 0; ch < 4; ch++) {
    const acc = new Float32Array(size * size); let amp = 1, tot = 0;
    for (let cells = 4; cells <= 128; cells *= 2) {
      const g = new Float32Array(cells * cells).map(() => r());
      for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) {
        const fx = x / size * cells, fy = y / size * cells, ix = fx | 0, iy = fy | 0, u = sstep(0, 1, fx - ix), v = sstep(0, 1, fy - iy), G = (a, b) => g[(b % cells) * cells + a % cells];
        acc[y * size + x] += amp * lerp(lerp(G(ix, iy), G(ix + 1, iy), u), lerp(G(ix, iy + 1), G(ix + 1, iy + 1), u), v);
      }
      tot += amp; amp *= .55;
    }
    for (let i = 0; i < acc.length; i++) d[i * 4 + ch] = clamp((acc[i] / tot - .5) * 1.7 + .5) * 255;
  }
  const t = new THREE.DataTexture(d, size, size); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.magFilter = THREE.LinearFilter; t.minFilter = THREE.LinearMipmapLinearFilter; t.generateMipmaps = true; t.anisotropy = 4; t.needsUpdate = true; return t;
}

/* ---------- материал с цветом/шероховатостью в вершинах ---------- */
export function vertMat(opts = {}, fabric = 0) {
  const m = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 1, metalness: 0, ...opts });
  m.onBeforeCompile = s => {
    s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec2 rm;varying vec2 vRM;varying vec3 vBP;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvRM=rm;vBP=position;');
    s.fragmentShader = s.fragmentShader.replace('#include <common>', '#include <common>\nvarying vec2 vRM;varying vec3 vBP;float h31(vec3 p){p=fract(p*.3183+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}float vn(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z);}')
      .replace('#include <color_fragment>', `#include <color_fragment>\n${fabric ? `float hf=h31(floor(vBP*${fabric.toFixed(1)}));diffuseColor.rgb*=mix(1.,.93+.14*hf,step(.75,vRM.x));if(vRM.x>.962){float sp=vn(vBP*vec3(980.,620.,980.)),s2=vn(vBP*vec3(310.,190.,310.)+5.);float k=smoothstep(.34,.70,sp*.62+s2*.38),fd=1.-smoothstep(1.2,4.,vViewPosition.z);diffuseColor.rgb*=mix(1.,.72+.44*k,fd);}` : ''}`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=vRM.x;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=vRM.y;');
    if (fabric) s.fragmentShader = s.fragmentShader.replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
{float fdg=1.-smoothstep(1.5,7.,vViewPosition.z);if(fdg>.01&&vRM.x>.3){float cl=step(.75,vRM.x);float hh=mix(vn(vBP*520.)*.00016+vn(vBP*150.)*.00010,vn(vBP*vec3(420.,150.,420.))*.0005+vn(vBP*45.)*.00030,cl)*fdg;vec3 sx=dFdx(-vViewPosition),sy=dFdy(-vViewPosition);vec3 r1=cross(sy,normal),r2=cross(normal,sx);float dt=dot(sx,r1);vec3 gd=sign(dt)*(dFdx(hh)*r1+dFdy(hh)*r2);normal=normalize(abs(dt)*normal-gd);}}`)
      .replace('#include <opaque_fragment>', `if(vRM.x>.5&&vRM.x<.66){float rim=pow(1.-max(dot(normal,normalize(vViewPosition)),0.),3.);outgoingLight+=diffuseColor.rgb*vec3(.55,.16,.09)*(reflectedLight.directDiffuse+.35*reflectedLight.indirectDiffuse)*rim*1.2;}
#include <opaque_fragment>`);
  };
  m.customProgramCacheKey = () => 'vm' + fabric; return m;
}

/* ---------- сборщик геометрии ---------- */
const col = new THREE.Color();
export const C = hex => { col.set(hex); return [col.r, col.g, col.b]; };
export class Buf {
  constructor() { this.p = []; this.n = []; this.u = []; this.c = []; this.r = []; this.i = []; }
  get count() { return this.p.length / 3; }
  tri(a, b, c) { this.i.push(a, b, c); }
  vert(x, y, z, nx, ny, nz, u, v, c, ro = .9, me = 0) { this.p.push(x, y, z); this.n.push(nx, ny, nz); this.u.push(u, v); this.c.push(c[0], c[1], c[2]); this.r.push(ro, me); return this.count - 1; }
  geo(recalc) {
    const g = new THREE.BufferGeometry(), A = (n, a, s) => g.setAttribute(n, new THREE.Float32BufferAttribute(a, s));
    A('position', this.p, 3); A('normal', this.n, 3); A('uv', this.u, 2); A('color', this.c, 3); A('rm', this.r, 2);
    g.setIndex(this.i); if (recalc) g.computeVertexNormals(); g.computeBoundingSphere(); g.computeBoundingBox(); return g;
  }
}
const W1 = [1, 1, 1];
export class Builder {
  constructor(cell = 260) { this.cell = cell; this.m = new Map(); this.rec = null; this.nest = 0; this.grp = null; this.at(0, 0, 0, 0); }
  // запись примитивов: из неё solid.js строит столкновения, поэтому упор всегда совпадает с тем, что нарисовано
  R(...a) { if (this.rec && !this.nest && !Object.hasOwn(this, 'buf')) { a.tag = this.tag; this.rec.push(a); } }
  // собрать всё, что нарисует f, в одну группу вершин: такой предмет можно сломать и убрать из общего меша
  grab(f) { const g = this.grp = new Map(), n = this.nest; this.nest++; f(); this.nest = n; this.grp = null; return [...g].map(([b, [v, i]]) => ({ b, v, n: b.count - v, i, ni: b.i.length - i })); }
  at(x, y, z, yaw = 0, tag) { this.tag = tag; this.ox = x; this.oy = y; this.oz = z; this.cs = Math.cos(yaw); this.sn = Math.sin(yaw); this.key = Math.floor(x / this.cell) + ',' + Math.floor(z / this.cell); return this; }
  buf(mat) { const k = mat + '|' + this.key; let b = this.m.get(k); if (!b) this.m.set(k, b = new Buf()); if (this.grp && !this.grp.has(b)) this.grp.set(b, [b.count, b.i.length]); return b; }
  // a,b,c,d — против часовой снаружи; uv [u0,v0,u1,v1]
  quad(mat, a, b, c, d, uv = [0, 0, 1, 1], cl = W1, ao = 1, ro = .9, me = 0) {
    const B = this.buf(mat), T = p => [this.ox + p[0] * this.cs + p[2] * this.sn, this.oy + p[1], this.oz - p[0] * this.sn + p[2] * this.cs];
    const P = [T(a), T(b), T(c), T(d)], e1 = P[1].map((v, i) => v - P[0][i]), e2 = P[2].map((v, i) => v - P[0][i]);
    let nx = e1[1] * e2[2] - e1[2] * e2[1], ny = e1[2] * e2[0] - e1[0] * e2[2], nz = e1[0] * e2[1] - e1[1] * e2[0]; const l = Math.hypot(nx, ny, nz) || 1; nx /= l; ny /= l; nz /= l;
    const lo = Math.min(P[0][1], P[1][1], P[2][1], P[3][1]), U = [[uv[0], uv[1]], [uv[2], uv[1]], [uv[2], uv[3]], [uv[0], uv[3]]], s = B.count;
    if (this.rec) this.R(2, mat, P, ny); P.forEach((p, i) => { const f = ao < 1 && p[1] < lo + .01 ? ao : 1; B.vert(p[0], p[1], p[2], nx, ny, nz, U[i][0], U[i][1], [cl[0] * f, cl[1] * f, cl[2] * f], ro, me); });
    B.i.push(s, s + 1, s + 2, s, s + 2, s + 3); return this;
  }
  tri(mat, a, b, c, uv, cl = W1) { return this.quad(mat, a, b, c, c, uv, cl); }
  // коробка: центр по x,z, низ по y. us — метров на тайл
  box(mat, x, y, z, sx, sy, sz, o = {}) {
    const hx = sx / 2, hz = sz / 2, us = o.us || 3, c = o.c || W1, ao = o.ao || 1, r = o.r ?? .9, me = o.m || 0, y1 = y + sy, x0 = x - hx, x1 = x + hx, z0 = z - hz, z1 = z + hz, f = o.f || 'fblrt', vy = o.uy || us, q = (m, a, b, cc, d, uv, cl, a2) => this.quad(m, a, b, cc, d, uv, cl, a2, r, me);
    const ou = o.ou || 0, ov = o.ov || 0; if (this.rec) this.R(0, mat, this.ox + x * this.cs + z * this.sn, this.oy + y, this.oz - x * this.sn + z * this.cs, hx, sy, hz, this.cs, this.sn, f); this.nest++;
    if (f.includes('f')) q(mat, [x0, y, z1], [x1, y, z1], [x1, y1, z1], [x0, y1, z1], [ou, ov, ou + sx / us, ov + sy / vy], c, ao);
    if (f.includes('b')) q(mat, [x1, y, z0], [x0, y, z0], [x0, y1, z0], [x1, y1, z0], [ou, ov, ou + sx / us, ov + sy / vy], c, ao);
    if (f.includes('r')) q(mat, [x1, y, z1], [x1, y, z0], [x1, y1, z0], [x1, y1, z1], [ou, ov, ou + sz / us, ov + sy / vy], c, ao);
    if (f.includes('l')) q(mat, [x0, y, z0], [x0, y, z1], [x0, y1, z1], [x0, y1, z0], [ou, ov, ou + sz / us, ov + sy / vy], c, ao);
    if (f.includes('t')) q(o.top || mat, [x0, y1, z1], [x1, y1, z1], [x1, y1, z0], [x0, y1, z0], [0, 0, sx / us, sz / us], o.tc || c, 1);
    // низ видно у всего, что нависает: козырьки, балконы, крыши магазинов
    if (f.includes('d') || !o.f && y > 1.2 && sx > .28 && sz > .28) q(mat, [x0, y, z0], [x1, y, z0], [x1, y, z1], [x0, y, z1], [0, 0, sx / us, sz / us], [c[0] * .62, c[1] * .62, c[2] * .62], 1);
    this.nest--; return this;
  }
  // двускатная крыша, конёк вдоль x
  gable(roof, wall, x, y, z, sx, h, sz, o = {}) {
    const ov = o.ov ?? .45, hx = sx / 2, hz = sz / 2, k = h / hz, X0 = x - hx - ov, X1 = x + hx + ov, zo = hz + ov, yo = y - k * ov, c = o.c || W1, t = .1, len = Math.hypot(zo, h + k * ov), us = 2.4;
    this.quad(roof, [X0, yo + t, z + zo], [X1, yo + t, z + zo], [X1, y + h + t, z], [X0, y + h + t, z], [0, 0, (X1 - X0) / us, len / us], c);
    this.quad(roof, [X1, yo + t, z - zo], [X0, yo + t, z - zo], [X0, y + h + t, z], [X1, y + h + t, z], [0, 0, (X1 - X0) / us, len / us], c);
    const dc = [c[0] * .45, c[1] * .45, c[2] * .45];
    this.quad(roof, [X1, yo, z + zo], [X0, yo, z + zo], [X0, y + h, z], [X1, y + h, z], [0, 0, 1, 1], dc); this.quad(roof, [X0, yo, z - zo], [X1, yo, z - zo], [X1, y + h, z], [X0, y + h, z], [0, 0, 1, 1], dc);
    for (const s of [1, -1]) { const a = s > 0 ? X0 : X1, b = s > 0 ? X1 : X0; this.quad('paint', [a, yo - .08, z + s * zo], [b, yo - .08, z + s * zo], [b, yo + t, z + s * zo], [a, yo + t, z + s * zo], [0, 0, 1, 1], o.trim || W1); }
    const wc = o.wc || W1;
    this.quad(wall, [x + hx, y, z + hz], [x + hx, y, z - hz], [x + hx, y + h, z], [x + hx, y + h, z], [0, 0, sz / 3, h / 3], wc);
    this.quad(wall, [x - hx, y, z - hz], [x - hx, y, z + hz], [x - hx, y + h, z], [x - hx, y + h, z], [0, 0, sz / 3, h / 3], wc);
    return this;
  }
  cyl(mat, x, y, z, r0, r1, h, n = 10, o = {}) {
    const c = o.c || W1, us = o.us || 2, B = this.buf(mat); if (this.rec) this.R(1, mat, this.ox + x * this.cs + z * this.sn, this.oy + y, this.oz - x * this.sn + z * this.cs, r0, r1, h, !!o.cap); this.nest++;
    for (let i = 0; i < n; i++) {
      const a = i / n * TAU, b = (i + 1) / n * TAU, sa = Math.sin(a), ca = Math.cos(a), sb = Math.sin(b), cb = Math.cos(b);
      this.quad(mat, [x + sa * r0, y, z + ca * r0], [x + sb * r0, y, z + cb * r0], [x + sb * r1, y + h, z + cb * r1], [x + sa * r1, y + h, z + ca * r1], [a * r0 / us, 0, b * r0 / us, h / us], c, o.ao || 1, o.r ?? .9, o.m || 0);
      const N = B.count; // сгладить нормали боковины
      [[sa, ca], [sb, cb], [sb, cb], [sa, ca]].forEach(([s, cc], j) => { const q = (N - 4 + j) * 3; B.n[q] = s * this.cs + cc * this.sn; B.n[q + 1] = (r0 - r1) / h; B.n[q + 2] = -s * this.sn + cc * this.cs; });
      if (o.cap && r1 > .01) this.quad(mat, [x, y + h, z], [x + sa * r1, y + h, z + ca * r1], [x + sb * r1, y + h, z + cb * r1], [x, y + h, z], [0, 0, 1, 1], o.cc || c);
    }
    this.nest--; return this;
  }
  // брус между двумя точками
  beam(mat, a, b, w, c = W1, h = w, r = .9, me = 0) {
    if (this.rec) { const T = p => [this.ox + p[0] * this.cs + p[2] * this.sn, this.oy + p[1], this.oz - p[0] * this.sn + p[2] * this.cs]; this.R(3, mat, T(a), T(b), w, h); } this.nest++; const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], L = Math.hypot(...d) || 1; d.forEach((v, i) => d[i] = v / L);
    const up = Math.abs(d[1]) > .95 ? [1, 0, 0] : [0, 1, 0], X = (p, q) => [p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]];
    let s = X(d, up); const sl = Math.hypot(...s); s = s.map(v => v / sl * w / 2); let t = X(s, d); const tl = Math.hypot(...t); t = t.map(v => v / tl * h / 2);
    const P = (o, i, j) => [o[0] + s[0] * i + t[0] * j, o[1] + s[1] * i + t[1] * j, o[2] + s[2] * i + t[2] * j], cs = [[1, -1], [1, 1], [-1, 1], [-1, -1]];
    for (let i = 0; i < 4; i++) { const m = cs[i], n = cs[(i + 1) % 4]; this.quad(mat, P(a, ...m), P(b, ...m), P(b, ...n), P(a, ...n), [0, 0, L, .2], c, 1, r, me); }
    this.quad(mat, P(b, 1, -1), P(b, -1, -1), P(b, -1, 1), P(b, 1, 1), [0, 0, .2, .2], c, 1, r, me); this.quad(mat, P(a, -1, -1), P(a, 1, -1), P(a, 1, 1), P(a, -1, 1), [0, 0, .2, .2], c, 1, r, me); this.nest--; return this;
  }
  meshes(mats, parent, o = {}) {
    for (const [k, b] of this.m) { const name = k.split('|')[0], mesh = new THREE.Mesh(b.geo(), mats[name]); if (!mats[name]) console.warn('нет материала', name); mesh.castShadow = !(o.noCast || []).includes(name); mesh.receiveShadow = true; mesh.matrixAutoUpdate = false; mesh.name = name; parent.add(mesh); }
    this.m.clear();
  }
}
