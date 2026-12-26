// Живой покров вокруг камеры: трава под цвет земли, бурьян у заборов, камни и мусор на обочине
import * as THREE from 'three';
import { clamp, lerp, sstep, TAU } from './util.js';
import { U, TX } from './mats.js';
import { W, height, railDist, edgeDist, roadDist, inForest, query, paved } from './world.js';

const hs = (i, j, s) => { let n = Math.imul(i, 374761393) + Math.imul(j, 668265263) + Math.imul(s, 1274126177); n = Math.imul(n ^ (n >>> 13), 1274126177); return ((n ^ (n >>> 16)) >>> 0) / 4294967296; };
const vn = (x, z, s) => { const i = Math.floor(x), j = Math.floor(z), u = sstep(0, 1, x - i), v = sstep(0, 1, z - j); return lerp(lerp(hs(i, j, s), hs(i + 1, j, s), u), lerp(hs(i, j + 1, s), hs(i + 1, j + 1, s), u), v); };
// что рядом: 1 — внутри препятствия, 2 — впритык к забору или стене
const by = (x, z, R) => { let r = 0; query(x, z, R, q => { const dx = x - q.x, dz = z - q.z; if (q.t) { if (Math.hypot(dx, dz) < q.r) { r = 1; return true; } return false; } const e = Math.max(Math.abs(dx * q.c - dz * q.s) - q.hx, Math.abs(dx * q.s + dz * q.c) - q.hz); if (e < .04 && !q.thin) { r = 1; return true; } if (e < R) r = 2; return false; }); return r; };

class Layer { // сетка едет за камерой, перекладываются только новые клетки
  constructor(scene, geo, mat, R, step, put) {
    this.R = R; this.step = step; this.put = put; const N = this.N = Math.ceil(2 * R / step), n = N * N; this.m = new THREE.InstancedMesh(geo, mat, n); this.m.instanceColor = new THREE.InstancedBufferAttribute(this.C = new Float32Array(n * 3), 3); this.A = this.m.instanceMatrix.array; this.A.fill(0); this.m.instanceMatrix.setUsage(THREE.DynamicDrawUsage); this.m.instanceColor.setUsage(THREE.DynamicDrawUsage); this.m.frustumCulled = false; this.m._o = 40; this.m.receiveShadow = true; this.m.matrixAutoUpdate = false; this.I = new Int32Array(n).fill(1e9); this.J = new Int32Array(n).fill(1e9); this.cx = 1e9; this.cz = 1e9; this.o = {}; scene.add(this.m);
  }
  update(cx, cz) {
    const { step: s, N, R, I, J, A, C, o } = this; if (Math.abs(cx - this.cx) < s * 4 && Math.abs(cz - this.cz) < s * 4) return; this.cx = cx; this.cz = cz; const i0 = Math.floor((cx - R) / s), j0 = Math.floor((cz - R) / s);
    for (let j = j0; j < j0 + N; j++) for (let i = i0; i < i0 + N; i++) {
      const k = (((j % N) + N) % N) * N + ((i % N) + N) % N; if (I[k] === i && J[k] === j) continue; I[k] = i; J[k] = j; const x = (i + hs(i, j, 1)) * s, z = (j + hs(i, j, 2)) * s, q = k * 16; o.h = 0; this.put(x, z, i, j, o);
      if (!o.h) { A.fill(0, q, q + 16); A[q + 15] = 1; continue; } const c = Math.cos(o.a) * o.w, n = Math.sin(o.a) * o.w; A[q] = c; A[q + 1] = 0; A[q + 2] = -n; A[q + 4] = o.lx; A[q + 5] = o.h; A[q + 6] = o.lz; A[q + 8] = n; A[q + 9] = 0; A[q + 10] = c; A[q + 12] = x; A[q + 13] = o.y; A[q + 14] = z; A[q + 15] = 1; C[k * 3] = o.r; C[k * 3 + 1] = o.g; C[k * 3 + 2] = o.b;
    }
    this.m.instanceMatrix.needsUpdate = this.m.instanceColor.needsUpdate = true;
  }
}

const NZ = `uniform sampler2D uN;uniform float uT,uWind,uSnow,uR,uWet;varying vec3 vG;varying vec2 vT;varying float vH;`;
function grassMat(q, R) {
  const m = new THREE.MeshStandardMaterial({ map: TX.gras, alphaTest: .34, side: 2, roughness: 1, envMapIntensity: .9 }); if (q.ms) m.alphaToCoverage = true;
  m.onBeforeCompile = s => {
    Object.assign(s.uniforms, { uN: U.noise, uT: U.time, uWind: U.wind, uSnow: U.snow, uWet: U.wet, uR: { value: R + 2 } });
    s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\n' + NZ).replace('#include <beginnormal_vertex>', 'vec3 objectNormal=vec3(position.x*.5,1.,position.z*.5);').replace('#include <color_vertex>', '').replace('#include <begin_vertex>', `#include <begin_vertex>
      {vec2 P=instanceMatrix[3].xz;vec4 a=textureLod(uN,P*.0045,0.),b=textureLod(uN,P*.031,0.),c=textureLod(uN,P*.21,0.);float mud=instanceColor.r;
      float yk=smoothstep(.40,.62,b.b*.6+c.g*.4),mm=smoothstep(.42,.60,mud+(b.g-.5)*.9+(c.a-.5)*.34),sn=smoothstep(.545,.625,a.r*.34+b.r*.42+c.b*.20-mm*.10+.03+uSnow*.62);
      vec3 g=mix(vec3(.112,.078,.018),vec3(.150,.106,.036),yk);g=mix(vec3(dot(g,vec3(.3,.59,.11))),g,.78);g*=.80+.62*c.r;g=mix(g,g*vec3(.72,.86,.60),smoothstep(.5,.75,a.b)*.6);g*=mix(1.,1.30,instanceColor.g)*(.84+.34*instanceColor.b);g=mix(g,vec3(.095,.072,.046),mm*.55);vG=g*mix(1.,.80,uWet);
      float k=(1.-mix(.86,.35,instanceColor.g)*sn)*(1.-mix(.62,.2,instanceColor.g)*mm)*(1.-smoothstep(uR*.70,uR*.98,distance(P,cameraPosition.xz)));transformed*=vec3(mix(.12,1.,k),k,mix(.12,1.,k));if(k<.36)transformed=vec3(0.);
      vH=position.y;vT=uv;float gs=.5+.5*sin(uT*.8+P.x*.06+P.y*.045);float sw=position.y*position.y*uWind*(.05+.12*gs)*(1.+.6*sin(uT*3.1+P.x*1.7+P.y*2.3));transformed.x+=sw;transformed.z+=sw*.4;}`);
    s.fragmentShader = s.fragmentShader.replace('#include <common>', '#include <common>\n' + NZ).replace('#include <color_fragment>', '').replace('#include <map_fragment>', `vec4 tg=texture2D(map,vMapUv);{vec2 au=vMapUv*512.;float lq=.5*log2(max(max(dot(dFdx(au),dFdx(au)),dot(dFdy(au),dFdy(au))),1.));diffuseColor.a=min(1.,tg.a*(1.+lq*.30));}
      {float l=dot(tg.rgb,vec3(.3,.59,.11))/.114;vec3 h=tg.rgb/max(dot(tg.rgb,vec3(.3,.59,.11)),.004);diffuseColor.rgb=vG*mix(vec3(l),h*l*vec3(.9,.9,1.6),.35)*mix(.42,1.28,smoothstep(.0,.62,vH));}`)
      .replace('#include <normal_fragment_begin>', '#include <normal_fragment_begin>\nnormal=normalize(vNormal);').replace('#include <lights_fragment_end>', `#include <lights_fragment_end>
      #if NUM_DIR_LIGHTS>0
      {float bk=pow(max(dot(normalize(-vViewPosition),directionalLights[0].direction),0.),3.);reflectedLight.directDiffuse*=1.+bk*1.1*vH;}
      #endif`);
  };
  m.customProgramCacheKey = () => 'flora' + R; return m;
}
function tuft(cards) { const p = [], n = [], u = [], ix = []; for (let c = 0; c < cards; c++) { const a = c * Math.PI / cards + .2, x = Math.cos(a) * .5, z = Math.sin(a) * .5, ox = -z * .22 * (c % 2 ? 1 : -1), oz = x * .22 * (c % 2 ? 1 : -1), s = p.length / 3; for (const [e, y] of [[-1, 0], [1, 0], [1, 1], [-1, 1]]) { p.push(x * e * (1 + y * .12) + ox * (1 + y * .8), y, z * e * (1 + y * .12) + oz * (1 + y * .8)); n.push(0, 1, 0); u.push(e * .5 + .5, y); } ix.push(s, s + 1, s + 2, s, s + 2, s + 3); } const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(p, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(n, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(u, 2)); g.setIndex(ix); return g; }

export class Flora {
  constructor(scene, q) {
    const hi = q.fx, R = hi ? 46 : q.ms ? 30 : 20, st = hi ? .52 : q.ms ? .62 : .95; this.L = [];
    this.L.push(new Layer(scene, tuft(hi ? 3 : 2), grassMat(q, R), R, st, (x, z, i, j, o) => {
      const e = edgeDist(x, z), p = hs(i, j, 3); if (e < .12 || (e < 1.1 && p < .45) || railDist(x, z) < 5.5) return; const y = height(x, z); if (y < -1.3 || paved(x, z)) return; const near = by(x, z, .8); if (near === 1) return; const wood = inForest(x, z); if (wood && p < .5) return;
      const nv = vn(x * .085, z * .085, 7) * .65 + vn(x * .31, z * .31, 8) * .35, tall = clamp(sstep(.56, .74, nv) * sstep(1.2, 4, e) * (wood ? .5 : 1) + (near === 2 ? .85 : 0)); if (tall < .1 && nv < .30 && p < .8) return;
      const s = hs(i, j, 4); o.h = lerp(lerp(.13, .27, s), lerp(.42, .82, s), tall) * lerp(.6, 1, sstep(.2, 2, e)); o.w = lerp(lerp(.42, .70, hs(i, j, 5)), .85, tall * .7); o.y = y - .02 - o.h * .05; o.a = hs(i, j, 6) * TAU; o.lx = (hs(i, j, 9) - .5) * o.h * .5; o.lz = (hs(i, j, 10) - .5) * o.h * .5; o.r = clamp(1.05 - roadDist(x, z) / 24) * .75 + (railDist(x, z) < 26 ? .4 : 0); o.g = tall; o.b = hs(i, j, 11);
    }));
    if (hi || q.ms) { // щебень, комья, бумажки, бутылки вдоль дороги
      const g = new THREE.IcosahedronGeometry(1, 0), P = g.attributes.position; for (let i = 0; i < P.count; i++) { const k = .72 + .5 * hs(Math.round(P.getX(i) * 50), Math.round(P.getY(i) * 50 + P.getZ(i) * 91), 12); P.setXYZ(i, P.getX(i) * k, P.getY(i) * k, P.getZ(i) * k); } g.computeVertexNormals(); const m = new THREE.MeshStandardMaterial({ roughness: .9 }), Rs = hi ? 30 : 20;
      m.onBeforeCompile = s => { s.uniforms.uR = { value: Rs }; s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nuniform float uR;').replace('#include <begin_vertex>', '#include <begin_vertex>\ntransformed*=1.-smoothstep(uR*.6,uR*.95,distance(instanceMatrix[3].xz,cameraPosition.xz));'); }; m.customProgramCacheKey = () => 'stone' + Rs;
      this.L.push(new Layer(scene, g, m, Rs, hi ? .62 : .8, (x, z, i, j, o) => {
        const e = edgeDist(x, z), p = hs(i, j, 3), t = hs(i, j, 4); if (e < -.75 || e > 7 || p > lerp(.62, .05, sstep(.3, 2.4, e)) || railDist(x, z) < 3) return; if (by(x, z, .1) === 1) return; const y = height(x, z), junk = t > .955, s = junk ? lerp(.028, .062, hs(i, j, 13)) : .012 + .055 * t * t * t; o.w = s; o.h = junk ? s * (hs(i, j, 5) < .7 ? .16 : .5) : s * .7; o.a = hs(i, j, 6) * TAU; o.y = y + (e < 0 ? .055 : .0) + o.h * .3; o.lx = o.lz = 0; const v = .035 + .085 * hs(i, j, 7), c = junk ? [[.46, .45, .42], [.15, .19, .24], [.26, .12, .09], [.27, .21, .14], [.30, .29, .26]][hs(i, j, 8) * 5 | 0] : [v, v * .95, v * .88]; o.r = c[0]; o.g = c[1]; o.b = c[2];
      }));
    }
  }
  set visible(v) { if (v !== this.v) { this.v = v; for (const l of this.L) l.m.visible = v; } }
  update(x, z) { for (const l of this.L) l.update(x, z); }
}
