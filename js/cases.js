// Случаи в свободной езде: режиссёр выбирает, что и где произойдёт, следит за актёрами и убирает за ними.
// Сценарий каждого случая — обычный async-код в case_run.js, как у миссий
import * as THREE from 'three';
import { V, clamp, lerp, damp, rnd, pick, angDiff, PI, TAU } from './util.js';
import { W, surf, free, nearest, route, depth, at, roadDist } from './world.js';
import { WHO } from './lines.js';
import { E } from './case_lines.js';
import { Human } from './human.js';
import { Ped, Drv } from './ai.js';
import { PPL, loadPeople } from './people.js';
import { Beast, PAL as PB } from './life.js';
import { EV, AMB, back } from './case_run.js';
import { dropCine } from './face.js';
import { wear, strip } from './case_props.js';
export const D2 = (a, b, c, d) => Math.hypot(a - c, b - d), STOP = { stop: 1 };

// по прямой от a до b можно пройти
export const clearTo = (ax, az, bx, bz, r = .3) => { const d = D2(ax, az, bx, bz), n = Math.ceil(d / .5); for (let i = 1; i < n; i++) if (!free(ax + (bx - ax) * i / n, az + (bz - az) * i / n, r)) return false; return true; };
// актёр: прохожий под управлением сценария
export class Act {
  constructor(c, p) { this.c = c; this.G = c.G; this.p = p; this.h = p.h; this.pos = p.h.pos; this.tg = null; this.lp = null; this.face = 0; this.wv = 0; this.wt = 0; this.car = null; p.own = 'case'; p.foe = 0; p.brave = 0; p.stay = 0; p.gone = 0; p.ctl = dt => this.step(dt); }
  put(x, z, yaw = 0, loop = null) { const h = this.h; if (h.root.parent !== this.G.scene) { h.root.removeFromParent(); this.G.scene.add(h.root); } h.car = null; h.handL = h.handR = null; h.mesh.castShadow = true; this.p.put(x, z, yaw, loop); this.p.st = 'own'; this.lp = loop; this.face = yaw; this.tg = null; this.look = null; h.mesh.visible = true; return this; }
  loop(n) { this.lp = n || null; if (!this.tg) this.h.setLoop(this.lp); return this; }
  // смотреть на точку, человека, машину или на игрока (1)
  see(o) { this.look = o; return this; }
  go(x, z, v = 1.4, r = .6) { this.h.setLoop(null); this.h.act = null; this.tg = [x, z, v, r]; this.gt = 0; this.pa = null; return this; }
  run(pts, v = 5) { this.go(...pts[0], v, 1.6); this.pa = pts.slice(1); return this; }
  get on() { return this.p.on && this.p.st !== 'down' && this.p.st !== 'up'; }
  step(dt) {
    const h = this.h, P = h.pos; if (h.worn) for (const m of h.worn) if (m.name === 'skirt' || m.name === 'coat') { /* подол раздаётся на бегу, колени не пробивают ткань */ const k = clamp(h.sp / 4.5); m.scale.set(1 + k * .12, 1, 1 + k * .75); } if (this.p.st === 'flee') this.p.st = 'own'; if (this.tg) { const [x, z, v, r] = this.tg, d = D2(P.x, P.z, x, z); this.gt += dt; if (d < r || this.gt > 45) { if (this.pa?.length) { this.tg = [...this.pa.shift(), v, 1.6]; this.gt = 0; return; } this.tg = null; h.setLoop(this.lp); } else { this.p.go(x, z, v, dt); return; } }
    const o = this.look === 1 ? this.G.eye : this.look?.pos || this.look; if (o) this.face = Math.atan2(o.x - P.x, o.z - P.z); if (this.wv && (this.wt -= dt) < 0) { this.wt = rnd(2.2, 3.4); if (!h.act) h.play('wave', rnd(.9, 1.15)); }
    h.update(dt, { speed: 0, yaw: this.face, turn: 5 });
  }
}
// собака или кот со сценарием: идёт рядом, сидит, едет в машине
export class Pet extends Beast {
  think(dt, G) { const P = this.pos; if (this.car) { const c = this.car, s = this.hood ? V(0, c.T.hood + .02, c.T.L / 2 - .62) : V(-.34, .52, c.T.cab[1] - .52); s.applyQuaternion(c.root.quaternion).add(c.pos); P.copy(s); this.yaw = c.yaw + (this.hood ? 1.2 : 0); this.sp = 0; this.fl = s.y; this.lk = damp(this.lk, Math.sin(this.t * .6) * .7, 3, dt); this.lkp = 0; this.tr = 0; return; } this.fl = null; if (this.mind) { this.mind(dt, G); return; } super.think(dt, G); }
  // дойти до точки
  to(x, z, v, dt) { const P = this.pos, d = D2(P.x, P.z, x, z), a = Math.atan2(x - P.x, z - P.z); if (d < .4) v = 0; else this.yaw += clamp(angDiff(this.yaw, a), -dt * 6, dt * 6); this.sp = damp(this.sp, v, 4, dt); this.st = this.sp > .1 ? 'walk' : this.rest || 'sit'; if (this.sp > .02) { const X = P.x + Math.sin(this.yaw) * this.sp * dt, Z = P.z + Math.cos(this.yaw) * this.sp * dt; if (free(X, Z, .2)) { P.x = X; P.z = Z; } else { this.sd ||= Math.random() < .5 ? 1 : -1; this.yaw += dt * 9 * this.sd; this.hit = (this.hit || 0) + dt; if (this.hit > 1.5) { this.hit = 0; this.sd *= -1; } } } P.y = damp(P.y, surf(P.x, P.z, P.y + .6), 14, dt); this.wag = damp(this.wag, this.glad ? 1 : .3, 2, dt); this.tr = 0; return d; }
}

export class Case {
  constructor(D, id, amb) { this.D = D; this.G = D.G; this.id = id; this.amb = amb; this.w = []; this.dead = 0; this.t = 0; this.on = 0; this.act = []; this.cars = []; this.cops = []; this.props = []; this.pets = []; this.who = {}; this.x = this.z = null; this.ticks = []; this.S = D.S; this.n = D.S[id] || 0; }
  /* ---------- ожидания ---------- */
  until(f) { return new Promise((res, rej) => { if (this.dead) rej(STOP); else this.w.push({ f, res, rej }); }); }
  wait(s) { let t = 0; return this.until(dt => (t += dt) >= s); }
  bg(f) { Promise.resolve().then(f).catch(e => { if (e !== STOP) console.log('ERR случай', this.id, e?.stack || e); }); }
  tick(f) { this.ticks.push(f); return f; }
  off(f) { this.ticks = this.ticks.filter(q => q !== f); }
  update(dt) { this.t += dt; for (const f of [...this.ticks]) f(dt); for (const q of [...this.w]) { if (this.dead) break; const j = this.w.indexOf(q); if (j < 0) continue; let r; try { r = q.f(dt); } catch (e) { console.warn('случай', this.id, e); r = true; } if (r) { const i = this.w.indexOf(q); if (i >= 0) this.w.splice(i, 1); q.res(r); } } }
  stop() { throw STOP; }
  /* ---------- где игрок ---------- */
  d(o) { const p = o.car?.pos || o.pos || o; return D2(p.x, p.z, this.G.eye.x, this.G.eye.z); }
  get car() { const P = this.G.pl; return P.mode === 'car' && P.car && !P.car.crashing ? P.car : null; }
  get v() { return this.G.pl.car?.speedAll() || 0; }
  near(o, rf = 2.6, rc = 8.5) { const P = this.G.pl; return P.mode === 'car' ? !P.car.crashing && this.v < 3 && this.d(o) < rc : P.mode === 'foot' && !P.h.rag && this.d(o) < rf; }
  /* ---------- места ---------- */
  // участок дороги впереди, на расстоянии a…b и не на глазах
  road(a, b, o = {}) { const G = this.G, e = G.eye, c = G.pl.car, y = c && c.speedAll() > 3 ? Math.atan2(c.v.x, c.v.z) : G.camYaw; for (let k = 0; k < 46; k++) { const w = (o.any ? PI : Math.min(PI, .35 + k * .07)), A = y + rnd(-w, w), r = rnd(a, b), q = G.traffic.near(e.x + Math.sin(A) * r, e.z + Math.cos(A) * r); if (!q || q.d > 30 || q.e.t === 'D' && !o.yard) continue; const D = D2(q.x, q.z, e.x, e.z); if (D < a * .8 || D > b * 1.25 || D < 85 && !o.seen && G.sees(q.x, q.z)) continue; if (Math.min(q.s, q.e.len - q.s) < (o.end ?? 11) || W.crossing && D2(q.x, q.z, W.crossing.x, W.crossing.z) < 34 || W.tl && D2(q.x, q.z, W.tl.n.x, W.tl.n.z) < 20) continue; if (G.cars.some(c => !c.off_ && D2(c.pos.x, c.pos.z, q.x, q.z) < 9)) continue; const f = q.ux * Math.sin(y) + q.uz * Math.cos(y) < 0 ? -1 : 1, R = { ...q, ux: q.ux * f, uz: q.uz * f, w: q.e.w }; R.yaw = Math.atan2(R.ux, R.uz); if (o.lay) { const p = this.lay(R, 1); if (!p) continue; R.p = p; } if (o.side && !this.side(R, 1)) continue; this.x = R.x; this.z = R.z; return R; } this.D.T = Math.min(this.D.T, 5); return this.stop(); }
  // точка на обочине: s=1 — справа по ходу, l — сдвиг вдоль
  side(q, s = 1, o = 1.1, l = 0, r = .42) { for (let k = 0; k < 9; k++) { const O = (q.w / 2 + o + k * .45) * s, x = q.x + q.ux * l - q.uz * O, z = q.z + q.uz * l + q.ux * O; if (free(x, z, r) && depth(x, z) < .05 && clearTo(q.x + q.ux * l, q.z + q.uz * l, x, z)) return [x, z]; } return null; }
  curb(q, s, o, l) { return this.side(q, s, o, l) || this.side(q, -s, o, l) || (p => [p.x, p.z])(this.G.spotNear(q.x, q.z, .45, q.w / 2 + 1)); }
  // место для машины у обочины
  lay(q, s = 1, l = 0, o = 1.0) { for (let k = 0; k < 5; k++) { const O = (q.w / 2 + o - .3 + k * .4) * s, x = q.x + q.ux * l - q.uz * O, z = q.z + q.uz * l + q.ux * O; if ([-1.6, 0, 1.6].every(t => free(x + q.ux * t, z + q.uz * t, 1.0)) && depth(x, z) < .05) return { x, z, yaw: Math.atan2(q.ux, q.uz) }; } return null; }
  // адрес в d0…d1 метрах: место у дороги, куда можно доехать
  addr(d0, d1) { const G = this.G, e = G.eye; for (let k = 0; k < 60; k++) { const a = rnd(TAU), r = rnd(d0, d1), q = G.traffic.near(e.x + Math.sin(a) * r, e.z + Math.cos(a) * r); if (!q || q.d > 40) continue; const D = D2(q.x, q.z, e.x, e.z); if (D < d0 * .8 || D > d1 * 1.2 || Math.min(q.s, q.e.len - q.s) < 9) continue; q.w = q.e.w; q.yaw = Math.atan2(q.ux, q.uz); if (this.side(q, 1)) return q; } return this.stop(); }
  poi(k) { const p = W.poi[k], q = nearest(p.x, p.z, true); return { ...q, w: q.e.w, yaw: Math.atan2(q.ux, q.uz) }; }
  /* ---------- кто участвует ---------- */
  ped(o = {}) { const G = this.G, L = G.peds.list, ok = p => !p.own && p.st !== 'down' && (o.fem === undefined || !!p.h.look.fem === !!o.fem) && !this.act.some(a => a.p === p); const p = L.find(p => ok(p) && !p.on) || L.find(p => ok(p) && this.d(p.h) > 60 && !G.sees(p.h.pos.x, p.h.pos.z)) || L.find(p => !p.own && !p.on) || L.find(p => !p.own && p.st !== 'down' && this.d(p.h) > 40); if (!p) return this.stop(); p.hide(); const a = new Act(this, p); this.act.push(a); return a; }
  // особый герой: своя внешность, модель подгружается один раз
  async cast(key, look, dress) { const D = this.D; let p = D.sp.get(key); if (!p) { if (look.id && !PPL.has(look.id)) { let T = 0; const L = loadPeople(this.G.q, [look.id]).catch(() => { }).then(() => T = 1); void L; let t = 0; await this.until(dt => T || (t += dt) > 14); } if (look.id && !PPL.has(look.id)) return this.ped({ fem: look.fem ? 1 : 0 }); const h = new Human(look); this.G.scene.add(h.root); p = new Ped(this.G, h); p.hide(); p.spec = 1; p.own = 'case'; this.G.peds.list.push(p); D.sp.set(key, p); dress?.(h, wear); } if (p.act && !p.act.c.dead) return this.stop(); D.left = D.left.filter(q => q.p !== p); p.hide(); const a = new Act(this, p); p.act = a; this.act.push(a); return a; }
  // машина из потока
  auto(o = {}) { const G = this.G, L = G.traffic.cars.filter(c => !c.keep && c !== G.pl.car && !c.crashing && !c.owned && !c.parked && c.ai && (c.off_ || this.d(c) > 100 && !G.sees(c.pos.x, c.pos.z))), T = o.type ? L.filter(c => c.type === o.type) : L; const c = pick(T.filter(c => c.off_)) || T[0] || L[0]; if (!c) return this.stop(); c.keep = 1; c._n = c._n || c.npc; c._pw = c.pwr; c.ai.on = 0; c.ai.ram = 0; c.ai.pass = 0; c.ai.pw = 0; c.ai.stopEnd = 0; c.ai.p = null; c.ai.done = false; c.ai.rev = 0; c.lock = null; c.mad = 0; this.cars.push(c); if (o.x !== undefined) { G.show(c, o.x, o.z, o.yaw || 0, { engine: o.engine ?? true, lights: o.lights }); if (o.color) c.paint.color.set(o.color); } if (!c.drv && c._n) c.sit(c._n); if (o.empty) this.empty(c); return c; }
  empty(c) { const h = c.drv; if (h) { h.root.removeFromParent(); h.root.visible = false; h.car = null; c.drv = null; } }
  cop(x, z, yaw) { const P = this.G.police, c = P.cars.find((c, i) => i && c.off_ && !c.keep) || P.cars.find(c => !c.keep && c !== this.G.pl.car && (c.off_ || !this.G.sees(c.pos.x, c.pos.z))); if (!c) return this.stop(); c.fix(); c.keep = 1; c.off_ = 0; c.go = 0; c.root.visible = true; if (!c.drv) c.npc = this.G.seatNpc(c, 'cop'); c.kin = 0; c.place(x, z, yaw); c.engine = true; c.lights = true; c.ai.on = 0; c.ai.p = null; c.ai.rev = 0; this.cops.push(c); return c; }
  prop(m, x, y, z, yaw = 0, col = []) { m.position.set(x, y ?? surf(x, z), z); m.rotation.y = yaw; this.G.scene.add(m); const p = { m, col }; this.props.push(p); return p; }
  drop(p) { p.m.removeFromParent(); p.col.forEach(c => c.on = false); this.props = this.props.filter(q => q !== p); }
  pet(kind, x, z, i = 0) { const k = kind + i, D = this.D; let b = D.pp.get(k); if (!b) { b = new Pet(this.G.scene, kind, PB[kind][i]); D.pp.set(k, b); } b.car = null; b.mind = null; b.glad = 0; b.rest = 'sit'; b.fl = null; b.put(x, z); D.pets.add(b); this.pets.push(b); return b; }
  /* ---------- посадка и высадка ---------- */
  ride(a, c, right = 1) { const h = a.h; a.p.on = false; a.tg = null; h.root.visible = true; h.rag = null; h.act = null; h.setLoop(null); h.handL = h.handR = null; if (!right) this.empty(c); c.sit(h, !!right); h.car = c; if (right) c.pass = [h]; a.car = c; a.rt = right; h.worn?.forEach(m => { if (m.name === 'skirt' || m.name === 'coat') m.visible = false; }); this.G.snd.play('dshut', { v: .9, x: c.pos.x, z: c.pos.z }); }
  unride(a, x, z) { const c = a.car; if (!c) return a; a.car = null; if (a.rt) c.pass = null; else if (c.drv === a.h) c.drv = null; a.h.root.removeFromParent(); this.G.scene.add(a.h.root); a.h.car = null; a.h.worn?.forEach(m => m.visible = true); if (x === undefined) { const w = c.T.W / 2 + .5; for (const s of [-1, 1, -1.8, 1.8]) { const X = c.pos.x + c.fwd.z * w * s, Z = c.pos.z - c.fwd.x * w * s; if (free(X, Z, .3)) { x = X; z = Z; break; } } if (x === undefined) { const q = this.G.spotNear(c.pos.x, c.pos.z, .4, 2.2); x = q.x; z = q.z; } } a.put(x, z, c.yaw); this.G.snd.play('dopen', { v: .9, x: c.pos.x, z: c.pos.z }); return a; }
  // дойти до правой двери и сесть к игроку; ждём, пока он не за рулём
  async board(a, t = 'Садись за руль') { const G = this.G; let s = 0, m = 0, k = 0; a.wv = 0; await this.until(dt => { const c = this.car; if (!c) { if (!m) { m = 1; G.ui.obj(t + '  *F*'); a.see(1); } if (this.d(a) > 90) this.kill(); return 0; } if (m) { m = 0; G.ui.obj(''); } s += dt; const w = c.T.W / 2 + .45, x = c.pos.x - c.fwd.z * w - c.fwd.x * .1, z = c.pos.z + c.fwd.x * w - c.fwd.z * .1, d = D2(x, z, a.pos.x, a.pos.z); if (c.pass?.length || c.speedAll() > 6) { if (this.d(a) > 90) this.kill(); return 0; } if (d < .8 || s > 7 && d < 5) return 1; if ((k -= dt) < 0) { k = .35; const l = (a.pos.x - c.pos.x) * c.fwd.x + (a.pos.z - c.pos.z) * c.fwd.z, q = (a.pos.x - c.pos.x) * -c.fwd.z + (a.pos.z - c.pos.z) * c.fwd.x; if (q < w - .3) { const e = l > 0 ? 1 : -1, L = c.T.L / 2 + .5; a.go(c.pos.x + c.fwd.x * L * e - c.fwd.z * (Math.abs(l) > L - .3 ? w : clamp(q, -w, 0)), c.pos.z + c.fwd.z * L * e + c.fwd.x * (Math.abs(l) > L - .3 ? w : clamp(q, -w, 0)), 3.4, .2); } else a.go(x, z, 3.4, .3); } return 0; }); const c = this.car; if (!c) return this.board(a, t); this.ride(a, c, 1); this.rc = c; return c; }
  /* ---------- речь ---------- */
  async say(i, o = {}) {
    if (this.tlk) await this.until(() => !this.tlk); this.tlk = 1; const G = this.G, L = E[this.id].l[i], [r, t] = L, A = r === 'c' ? G.pl.h : o.at || this.who[r]; let v = 1; const far = A && r !== 'c' && !o.phone && !o.radio && !(A.car && A.car === G.pl.car); if (far) v = clamp(1.25 - this.d(A) / 34); const tok = this.tk = {}, d0 = 1.1 + t.length * .058; if (v > .03) G.ui.sub(r === 'c' ? WHO.c : E[this.id].n[r], t); let D = 0, e = 0; G.snd.say('e_' + this.id, i, { phone: o.phone, radio: o.radio, v })?.then?.(d => D = d); if (G.bk) G.bk.t = Math.max(G.bk.t, 7); const a = A instanceof Act ? A : null, lp = a?.lp; if (a && !a.tg && !a.car && (!lp || lp === 'arms')) a.h.setLoop('talk'); if (r === 'c' && G.pl.mode === 'foot' && !G.pl.h.loopN && !o.still) G.pl.h.setLoop('talk');
    try { await this.until(dt => (e += dt) > (D ? D + .26 : d0)); } finally { this.tlk = 0; if (this.tk === tok) G.ui.sub('', ''); if (a && !a.tg && a.h.loopN === 'talk') a.h.setLoop(a.lp); if (r === 'c' && G.pl.h.loopN === 'talk') G.pl.h.setLoop(null); }
  }
  async says(...I) { for (const i of I) await this.say(i); }
  /* ---------- игрок и кнопка ---------- */
  press(t, f, out) { let ok = 0; const G = this.G; return this.until(() => { if (ok) return 1; if (out?.()) return 2; if (!G.act && !G.cut && f()) G.act = { t: '[E] ' + t, f: () => { ok = 1; } }; return 0; }); }
  blip(o, col = '#67c7ff', x = {}) { this.G.blips.set('case' + (x.k || ''), { o: o.pos ? o : { pos: o }, col, icon: x.icon ?? '?', edge: x.edge ?? 1, r: 5 }); }
  noblip(k = '') { this.G.blips.delete('case' + k); }
  // просьба на дороге: человек машет, игрок может остановиться или проехать мимо
  async hail(a, txt, o = {}) {
    const G = this.G; this.blip(a); if (o.wave !== 0) a.wv = 1; a.see(1); let was = 0; this.bg(async () => { await this.until(() => this.d(a) < (this.car ? o.hr || 24 : o.hf || 11)); if (o.i !== undefined && !this.on) await this.say(o.i); }); const r = await this.press(txt, () => { if (!a.on && !o.any) return false; if (o.car && G.pl.mode !== 'car') { if (this.d(a) < 4 && !G.act) G.act = { t: o.car === 1 ? 'Нужна машина' : o.car }; return false; } return this.near(a, o.rf, o.rc); }, () => { const d = this.d(a); if (d < 45) was = 1; return was && d > 90 || d > 290 || this.t > (o.T || 150); });
    if (r === 2) { this.skip = was; return this.stop(); } this.on = 1; a.wv = 0; this.noblip(); if (!this.S.tip) { this.S.tip = 1; G.ui.toast('Синяя метка — случай на дороге: помоги или проезжай', 6); } return 1;
  }
  // довезти: вернёт 1 — приехали, 2 — не вышло
  async goal(x, z, t, o = {}) {
    const G = this.G, r = o.r || 5; G.ui.obj(t); G.mark('case', x, z, r, o.col || '#67c7ff', { h: 2.2 }); let out = 0, w = 0; const R = await this.until(dt => { const s = o.tick?.(dt); if (s) return s; const c = this.car, need = o.car === 0 ? 1 : this.rc ? c === this.rc : c; if (this.rc && (this.rc.hp <= 0 || this.rc.dead || this.rc.sunk)) return 2; if (!need) { if (!G.pl.car?.crashing) { out += dt; if (!w && out > .3) { w = 1; G.ui.obj('Вернись в машину  *F*'); } } if (out > 45 || this.rc && this.d(this.rc) > 110) return 2; return 0; } if (w) { w = 0; G.ui.obj(t); } out = 0; return D2(G.eye.x, G.eye.z, x, z) < r + (G.pl.car ? 1.2 : .3) && (!G.pl.car || this.v < 2.8 || o.pass) ? 1 : 0; });
    G.unmark('case'); G.ui.obj(''); G.ui.cnt(''); if (R === 1) G.snd.ui(1); return R;
  }
  // погоня за целью T; на месте игрока может быть любая машина
  hunt(c, dt, T, o = {}) { const a = c.ai; if (c.crashing || c.dead || c.up < .3) return; a.ram = o.ram ? 1 : 0; const P = T.pos, v = T.v || V(), d = D2(P.x, P.z, c.pos.x, c.pos.z), sp = Math.hypot(v.x, v.z); if (a.rev > 0) { a.rev -= dt; c.thr = -.9; c.brk = 0; c.steerIn = a.rs || .6; return; } if (d < (o.near || 26)) { const k = clamp(d / 24, .1, 1), s = o.lat || 0, f = T.fwd, ang = a.steerTo(P.x + v.x * k - (f ? f.z * s : 0), P.z + v.z * k + (f ? f.x * s : 0), 1.1); let w = o.ram ? sp + 7 : d > (o.gap || 11) ? sp + 5 : d > (o.gap || 11) * .6 ? sp : Math.max(0, sp - 4); if (Math.abs(ang) > .8) w = Math.min(w, 8); a.drive(Math.min(w, o.v || 24)); a.p = null; a.rt = 0; if (Math.abs(c.speed) < .7 && w > 3) { if ((a.st += dt) > 1.2) { a.st = 0; a.rev = 1.1; a.rs = -Math.sign(ang) || 1; } } else a.st = 0; } else { if ((a.rt = (a.rt || 0) - dt) < 0 || !a.p || a.done) { a.rt = 2.6; a.to(P.x, P.z); a.done = false; a.pass = 1; a.pw = 1; } a.vmax = o.v || 22; a.update(dt); } }
  // подогнать случайно застрявшую машину, пока её не видно
  unstick(c) { const a = c.ai, G = this.G; if (a?.p && a.stk > 3 && !c.crashing && !G.sees(c.pos.x, c.pos.z)) { const q = a.p(a.s = Math.min(a.p.len - 12, a.s + 8)); c.fix(); c.place(q.x - q.uz * a.lane, q.z + q.ux * a.lane, q.yaw); a.stk = 0; } }
  halt(c) { if (c.ai) c.ai.on = 0; c.thr = 0; c.brk = 1; c.hb = 0; c.steerIn = 0; }
  // выбор ответа; уехал — считается, что промолчал
  async ask(q, list, o) { const G = this.G; let r = -9; this.pick = 1; G.ui.choice(q, list).then(k => r = k); await this.until(() => r > -9 || o && this.d(o) > 45); this.pick = 0; if (r === -9) { G.ui.unchoose(); return -1; } return r; }
  give(n, rep = 0, t) { const G = this.G; if (n) G.pay(n); if (rep) G.respect(rep); if (t) G.ui.toast(t, 5); }
  ok(t) { this.done = 1; this.G.snd.ui(1); if (t) this.G.ui.flash(t); }
  kill() { this.D.finish(this); }
}

export class Cases {
  constructor(G) { this.G = G; G.cases = this; this.cur = null; this.am = null; this.T = rnd(16, 26); this.aT = rnd(9, 16); this.last = []; this.sp = new Map(); this.pp = new Map(); this.pets = new Set(); this.left = []; this.favT = 0; this.pT = 0; }
  get S() { return this.G.S.ev ||= {}; }
  can() { const G = this.G, P = G.pl; return !G.story.cur && !G.cut && !G.ending && !G.fixing && !G.story.near && !this.G.off_ev && P.hp > 0 && !P.h.rag && !(P.car?.crashing) && !G.police.lvl && (G.S.m > 0 || (G.stats.time || 0) > 100) && !(G.yard?.inn > .5); }
  // что сейчас вокруг: от этого зависит, какой случай уместен
  ctx() { const G = this.G, P = G.pl, h = G.hour, D = new Date(), e = G.eye; return { G, h, S: this.S, m: G.S.m, day: h > 7 && h < 20, night: h > 21 || h < 5, car: P.mode === 'car' ? P.car : null, foot: P.mode === 'foot', v: P.car?.speedAll() || 0, wx: G.wx, wet: G.wet, xmas: D.getMonth() === 11 && D.getDate() > 14 || D.getMonth() === 0 && D.getDate() < 12, at: (k, r) => { const p = W.poi[k]; return p && D2(p.x, p.z, e.x, e.z) < r; }, near: (x, z, r) => D2(x, z, e.x, e.z) < r }; }
  choose() { const X = this.ctx(), L = []; let s = 0; for (const [id, q] of Object.entries(EV)) { const n = this.S[id] || 0; if (q.once && n || this.last.includes(id) || !q.ok(X)) continue; const w = q.w * .22 ** Math.min(n, 3); s += w; L.push([id, w]); } let r = Math.random() * s; for (const [id, w] of L) if ((r -= w) <= 0) return id; return null; }
  run(id, force) {
    if (this.cur) { if (!force) return; this.finish(this.cur); } const c = this.cur = new Case(this, id); this.last.push(id); if (this.last.length > 9) this.last.shift(); this.G.snd.load('e_' + id); this.play(c, EV[id].f); return c;
  }
  async play(c, f) { try { await f(c); } catch (e) { if (e !== STOP) console.log('ERR случай', c.id, e?.stack || e); } this.finish(c); }
  finish(c) {
    if (c.dead) return; c.dead = 1; const G = this.G; if (this.cur === c) { this.cur = null; this.T = c.on ? rnd(34, 62) : c.t < 2 ? this.T > 0 && this.T < 9 ? this.T : 5 : rnd(14, 28); } if (this.am === c) { this.am = null; this.aT = rnd(16, 34); } const w = c.w; c.w = []; for (const q of w) q.rej(STOP); c.ticks = [];
    if (!c.amb) { G.unmark('case'); for (const k of ['', '2', '3']) G.blips.delete('case' + k); if (!G.story.cur) { G.ui.obj(''); G.ui.cnt(''); } if (c.pick) { c.pick = 0; G.ui.unchoose(); } if (c.on) { this.S[c.id] = (this.S[c.id] || 0) + 1; if (c.done) { G.stat('cases'); this.S.done = (this.S.done || 0) + 1; } G.save(); } }
    for (const a of c.act) { if (a.car) { const k = a.car, mine = k === G.pl.car; if (mine || a.rt) { c.dead = 0; try { c.unride(a); } finally { c.dead = 1; } } else { if (k.drv === a.h) k.drv = null; a.h.root.removeFromParent(); G.scene.add(a.h.root); a.h.root.visible = false; a.h.car = null; a.car = null; a.p.on = false; a.h.worn?.forEach(m => m.visible = true); if (k !== G.pl.car && k._n) k.sit(k._n); } } const p = a.p; p.ctl = null; p.act = null; a.h.hold?.(null); if (p.st === 'own') { p.st = 'walk'; p.e = null; a.h.setLoop(null); p.sp = rnd(1.15, 1.5); } if (p.spec) this.left.push({ p, t: 0 }); else p.own = 0; }
    for (const k of c.cars) { k.keep = 0; k.lock = null; k.civ = 1; k.armor = 1; if (k._pw) k.pwr = k._pw; k.o.keep = 0; k.nolock = 0; k.pass = null; if (k === G.pl.car) { k.owned = 1; continue; } const a = k.ai; a.on = 0; a.ram = 0; a.pass = 0; a.pw = 0; a.al = 6.5; a.lane = 1.8; a.stopEnd = 0; a.rev = 0; a.off = a.offT = 0; k.hb = 0; if (k.drv && k.hp > 25 && !k.dead) { k.engine = true; a.wander(); a.vmax = 12; } else { if (!k.drv) this.left.push({ k, t: 0 }); } } for (const k of c.cops) { if (k === G.pl.car) continue; k.keep = 0; k.go = 1; k.siren = false; k.ai.on = 0; k.ai.p = null; k.ai.ram = 0; }
    for (const p of c.props) this.left.push({ m: p.m, col: p.col, t: 0 }); for (const b of c.pets) this.left.push({ b, t: 0 }); c.props = []; c.end?.(); for (const a of c.act) { const A = a.h.actor; if (a.p.spec && A?.face) { A.close(0); A.face.dispose(); A.face = null; dropCine(a.h.look.id); } }
  }
  // миссия началась, арест, больница — всё убрать сразу
  abort() { for (const c of [this.cur, this.am]) if (c) this.finish(c); for (const q of this.left) this.wipe(q); this.left = []; }
  wipe(q) { if (q.m) { q.m.removeFromParent(); q.col?.forEach(c => c.on = false); } if (q.b) { q.b.on = 0; q.b.root.visible = false; q.b.car = null; this.pets.delete(q.b); } if (q.p) q.p.hide(); if (q.k && !q.k.keep && q.k !== this.G.pl.car && !q.k.drv) this.G.traffic.hide(q.k); }
  update(dt) {
    const G = this.G; if (G.story.cur || G.ending) { if (this.cur || this.am || this.left.length) this.abort(); this.T = Math.max(this.T, 12); return; }
    this.cur?.update(dt); this.am?.update(dt); for (const b of this.pets) { const d = D2(b.pos.x, b.pos.z, G.eye.x, G.eye.z); b.root.visible = d < 110; if (d < 110) b.update(dt, G); }
    const c = this.cur; if (c && !c.on && c.x !== null && (D2(c.x, c.z, G.eye.x, G.eye.z) > 330 || G.police.lvl)) this.finish(c); if (c?.on && G.police.lvl > 2 && !EV[c.id].cop) this.finish(c);
    if (!this.cur && (this.T -= dt) < 0) { this.T = 4; if (this.can()) { const id = this.choose(); if (id) { this.T = 30; this.run(id); } } }
    if (!this.am && (this.aT -= dt) < 0) { this.aT = 6; if (this.can() && AMB.length) { const f = pick(AMB.filter(q => q !== this.la && (!q.ok || q.ok(this.ctx())))); if (f) { this.la = f; const a = this.am = new Case(this, 'amb', 1); this.play(a, f.f); } } } if (this.am && this.am.x !== null && D2(this.am.x, this.am.z, G.eye.x, G.eye.z) > 210) this.finish(this.am);
    if ((this.pT -= dt) < 0) { this.pT = .5; this.left = this.left.filter(q => { q.t += .5; const o = q.m?.position || q.b?.pos || q.p?.h.pos || q.k.pos, d = D2(o.x, o.z, G.eye.x, G.eye.z); if (q.k && (q.k.keep || q.k.off_ || q.k === G.pl.car || q.k.drv)) return false; if (q.p && (!q.p.on || q.p.act)) { if (!q.p.act) q.p.hide(); return false; } if (d > 130 || d > 55 && !G.sees(o.x, o.z)) { this.wipe(q); return false; } return true; }); }
    this.favor(dt); this.visit();
  }
  // к Вере Павловне можно заезжать и потом
  visit() { const G = this.G, S = this.S, p = S.kp; if (!p || G.act || this.cur || G.pl.mode !== 'foot' || (G.stats.time || 0) - (S.kt || 0) < 480 || D2(p[0], p[1], G.eye.x, G.eye.z) > 2.6) return; G.act = { t: '[E] Занести Вере Павловне хлеб, 45 ₽', f: () => { if (G.S.money < 45) return G.ui.toast('Не хватает денег'); S.kt = G.stats.time || 0; G.pay(-45); G.snd.load('e_kol'); const c = this.cur = new Case(this, 'kol'); this.play(c, back); } }; }
  // должники среди ДПС: один раз закроют глаза
  favor(dt) { const G = this.G, S = this.S, P = G.police; if (P.lvl && !P.lock && !P.off && (S.ryab === 1 || S.dps === 1)) { if ((this.favT += dt) > 7) { this.favT = 0; if (S.ryab === 1) { S.ryab = 2; P.clear('Капитан Рябов в рации: «Этого не трогать, он меня из машины вытащил»'); } else { S.dps = 2; P.clear('ДПС: «Это который нам помог. Не видели мы его»'); } G.save(); } } else this.favT = 0; }
}
