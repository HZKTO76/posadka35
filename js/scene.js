// Катсцены миссий: постановка, камера по правилу 180°, объективы, свет, игра актёров и губы под речь
import { V, clamp, lerp } from './util.js';
import { free, ray, surf } from './world.js';
import { shotCam, glide, rig, eyeOf, Actor } from './cine.js';
import { loadClips, CLIPS } from './mocap.js';
import { DIR, HABIT } from './scene_dir.js';
import { L, WHO } from './lines.js';
import { dropCine } from './face.js';
import { vj } from './sound.js';
const D2 = (a, b, c, d) => Math.hypot(a - c, b - d), UPV = V(0, 1, 0);
const J1 = {}, js = (f, d) => J1[f] ||= (f === 'lips' ? fetch('audio/v/lips.json').then(r => r.ok ? r.json() : d) : vj(f)).catch(() => d), lips = () => js('lips', {});
const parse = s => { const [e = '', p = '', g = ''] = (s || '').split('|'), m = {}; for (const q of e.replace(/ [>n]/g, '').split('+')) { const [n, k] = q.trim().split(' '); if (n) m[n] = +k || .5; } return { emo: m, plan: p, ges: g, off: / >/.test(e), nod: / n/.test(e) }; };
export class Scene {
  constructor(story) { this.S = story; this.G = story.G; this.on = 0; this.heads = new Map(); this.A = []; }
  // подробные головы — только там, где есть запас по видеокарте; на телефоне остаются камера, свет и движения
  get hi() { return !this.G.ui.mob && !!(this.G.q.ms || this.G.q.fx); }
  // заранее: губы, движения и головы участников миссии
  async prep(id) {
    const T = L[id] || [], who = [...new Set(T.map(l => l[0]))].filter(w => HABIT[w]); lips(); js(id, []); loadClips([...new Set(['talk1', 'talk2', 'talk3', ...who.flatMap(w => HABIT[w]), ...(DIR[id] || []).map(s => s.split('|')[2]).filter(Boolean)])].filter(n => !CLIPS.has(n))); if (!this.hi) return; const keep = new Set(who.map(w => this.S.hum(w)).filter(Boolean)); for (const [h, a] of this.heads) if (!keep.has(h) && this.heads.size > 4) { a.face?.dispose(); a.face = null; dropCine(h.look.id); this.heads.delete(h); }
    for (const h of keep) await this.head(h);
  }
  // миссия кончилась: подробные головы освобождают видеопамять, остаётся только Царёв
  rest() { for (const [h, a] of this.heads) { if (h === this.G.pl.h) continue; if (a.face) { a.close(0, 1); a.face.dispose(); a.face = null; } dropCine(h.look.id); this.heads.delete(h); } }
  async head(h) { const a = h.actor || new Actor(h); if (!this.hi || a.face) { if (a.face) this.heads.set(h, a); return a; } this.heads.set(h, a); await a.load(this.G.g); return a; }
  begin(h, lead, near) {
    const G = this.G; this.end(); this.on = 1; this.t = 0; this.wk = null; G.ui.sub_?.classList?.add('c'); for (const p of G.peds.list) if (p.on && !p.foe && !p.own && D2(p.h.pos.x, p.h.pos.z, h.pos.x, h.pos.z) < 6) p.hide(); this.h = h; this.lead = lead; this.near = near; this.P = [h, ...near.map(n => n.h)]; this.A = this.P.map(p => p.actor || new Actor(p)); this.last = ''; this.out = null; this.shotN = 0; if (this.hi) for (const p of this.P) this.head(p);
    // ось действия: герой — собеседник; сторона камеры — где свободнее и где лица к свету
    const o = lead || h, dx = h.pos.x - o.pos.x, dz = h.pos.z - o.pos.z, l = Math.hypot(dx, dz) || 1; this.ax = lead ? [dx / l, dz / l] : [Math.sin(h.yaw), Math.cos(h.yaw)]; this.mid = V((h.pos.x + o.pos.x) / 2, (h.pos.y + o.pos.y) / 2 + 1.5, (h.pos.z + o.pos.z) / 2); let bs = -1; for (const s of [1, -1]) { const nx = this.ax[1] * s, nz = -this.ax[0] * s; let k = 0; for (const r of [1.4, 2.4, 3.6, 5]) k += free(this.mid.x + nx * r, this.mid.z + nz * r, .3) ? 1 : 0; const R = ray(this.mid, V(nx, 0, nz), 6, false); k += Math.min(6, R.d) * .4 + (G.dark < .4 ? (nx * G.g.sunD.x + nz * G.g.sunD.z) * .8 : 0); if (k > bs) { bs = k; this.side = s; } }
    // герой подходит последние шаги
    if (lead && DIR[this.S.key()]?.[this.i0 ?? -1]?.includes('|est|')) { const [ux, uz] = this.ax, k = 1.5; let ok = 1; for (let q = .3; q <= k; q += .3) if (!free(h.pos.x + ux * q, h.pos.z + uz * q, .28)) ok = 0; if (ok) { this.wk = [h.pos.x, h.pos.z]; h.pos.x += ux * k; h.pos.z += uz * k; h.pos.y = surf(h.pos.x, h.pos.z, h.pos.y + .6); h.sp = 1.3; } }
    this.A.forEach((a, i) => { if (this.wk && this.P[i] === h) return; const w = this.key(this.P[i]), c = HABIT[w]?.[0]; if (c && CLIPS.has(c)) { this.P[i].setLoop(null); a.body(c, { fade: .4 }); } });
  }
  walk(dt) { const w = this.wk, h = this.h, a = h?.actor; if (!w || !this.on || !a) return 0; const dx = w[0] - h.pos.x, dz = w[1] - h.pos.z, d = Math.hypot(dx, dz), v = clamp(d * 3.2, .35, 1.35); a.update(dt, { speed: v, yaw: Math.atan2(dx, dz) }); const m = Math.min(d, Math.max(.3, h.sp) * dt); if (d > .02) { h.pos.x += dx / d * m; h.pos.z += dz / d * m; h.pos.y = surf(h.pos.x, h.pos.z, h.pos.y + .5); } if (d < .05) { this.wk = null; const c = HABIT.c[0]; if (CLIPS.has(c)) a.body(c, { fade: .45 }); } return 1; }
  key(h) { for (const w of 'cdrsvnybwg') if (this.S.hum(w) === h) return w; return ''; }
  perp(k = 1) { return [this.ax[1] * this.side * k, -this.ax[0] * this.side * k]; }
  // точка для камеры годится: не в стене, никого и ничего перед объективом
  ok(p, tg, who) { if (!free(p.x, p.z, .22)) return 0; const v = V().subVectors(tg, p), l = v.length(); if (ray(p, v.divideScalar(l), l, false).d < l - .35) return 0; for (const h of this.P) { if (h === who) continue; const e = this.e(h), d = V().subVectors(e, p), t = d.dot(v); if (Math.hypot(d.x, d.z) < .46) return 0; if (t > .15 && t < l - .3 && d.addScaledVector(v, -t).setY(0).length() < .23) return 0; } for (const c of this.G.cars) if (!c.off_ && D2(c.pos.x, c.pos.z, p.x, p.z) < 1.25) return 0; return p.y > surf(p.x, p.z, p.y + 1) + .3; }
  e(h) { return h.P?.h.eye ? eyeOf(h) : V(h.pos.x, h.pos.y + 1.6, h.pos.z); }
  // план: точка камеры, цель, объектив, ход
  plan(k, S, T) {
    if (!this.hi && (k === 'cu' || k === 'xcu')) k = 'mcu'; // обычная голова вблизи проста — держим по грудь
    const s = this.e(S), t = T ? this.e(T) : V(Math.sin(S.yaw), 0, Math.cos(S.yaw)).multiplyScalar(1.6).add(s), f = V().subVectors(t, s).setY(0), d = Math.max(f.length(), .7); f.divideScalar(d); const [px, pz] = this.perp(), n = V(px, 0, pz), at = (a, b, y) => s.clone().addScaledVector(f, a).addScaledVector(n, b).add(V(0, y, 0)), mk = (p, l, mm, mv, ap) => ({ k, p, l, mm, mv, ap, S, T });
    const Q = {
      ots: () => [mk(at(d + .80, .54, .05), s.clone().addScaledVector(n, -.16).add(V(0, -.08, 0)), 60, [-.05, .03, 0], .6), mk(at(d + .60, .66, .04), s.clone().addScaledVector(n, -.14).add(V(0, -.07, 0)), 50, [-.05, .02, 0], .5)],
      mcu: () => [mk(at(1.55, .62, -.02), s.clone().add(V(0, -.13, 0)), 50, [-.07, .02, .01], .6), mk(at(1.2, .85, 0), s.clone().add(V(0, -.12, 0)), 40, [-.05, 0, 0], .5)],
      cu: () => [mk(at(1.45, .52, -.03), s.clone().add(V(0, -.035, 0)), 85, [-.09, .02, .005], .8), mk(at(1.15, .72, -.02), s.clone().add(V(0, -.04, 0)), 70, [-.06, .02, 0], .7), mk(at(.95, .30, 0), s.clone().add(V(0, -.04, 0)), 60, [-.05, 0, 0], .7)],
      xcu: () => [mk(at(1.35, .34, -.01), s.clone().add(V(0, -.012, 0)), 110, [-.06, .01, 0], .95), mk(at(1.0, .45, 0), s.clone().add(V(0, -.02, 0)), 85, [-.04, 0, 0], .9)],
      two: () => { const m = s.clone().lerp(t, .5); return [mk(m.clone().addScaledVector(n, 2.35).add(V(0, -.18, 0)), m.clone().add(V(0, -.18, 0)), 40, [.10, .05, 0], .35), mk(m.clone().addScaledVector(n, 1.8).add(V(0, -.1, 0)), m.clone().add(V(0, -.14, 0)), 32, [.08, .03, 0], .3)]; },
      low: () => [mk(at(1.5, .55, -.62), s.clone().add(V(0, -.10, 0)), 35, [-.10, .04, .02], .4), mk(at(1.2, .8, -.5), s.clone().add(V(0, -.1, 0)), 32, [-.06, 0, 0], .4)],
      est: () => { const m = s.clone().lerp(t, .5), o = []; for (const [r, y, a] of [[4.6, .55, .55], [3.9, .2, -.5], [3.4, .1, .3], [2.7, 0, 0]]) o.push(mk(m.clone().addScaledVector(n, r * Math.cos(a)).addScaledVector(f, r * Math.sin(a)).add(V(0, y, 0)), m.clone().add(V(0, -.32, 0)), 32, [.42, -.18, 0], .22)); return o; }
    };
    for (const kk of [k, 'cu', 'mcu', 'ots', 'two']) for (const q of (Q[kk] || Q.cu)()) if (this.ok(q.p, q.l, S)) { q.k = kk; return q; } for (const q of [.9, .7]) { const p = at(q, .25, .02); if (free(p.x, p.z, .15)) return mk(p, s.clone().add(V(0, -.05, 0)), 40, [0, 0, 0], .5); } return null;
  }
  cutTo(q, dur) { if (!q) return; const G = this.G; for (const p of G.peds.list) if (p.on && !p.foe && !p.own && (D2(p.h.pos.x, p.h.pos.z, q.p.x, q.p.z) < 3.6 || D2(p.h.pos.x, p.h.pos.z, q.l.x, q.l.z) < 3)) p.hide(); this.q = q; this.qt = 0; this.qd = Math.max(1.4, dur); this.shotN++; q.seed = this.shotN * 7.3; const s = this; for (const a of this.A) { a.close(this.hi && q.k !== 'est' && this.e(a.h).distanceTo(q.p) < 3.4, 1); a.cut(); if (this.hi && a.h === this.h && a.h.accM && G.dark > .5) a.h.accM.visible = false; this.show(a.h, a.h === q.S || q.k === 'est' || q.k === 'two' || q.k === 'ots'); } this.C = G.cut = { nofill: 1, dof: G.q.fx ? q.ap : .12, foc: q.S ? this.e(q.S) : q.l, bars: 1, f: (dt, cam) => s.cam(dt, cam), light: g => s.light(g) }; G.snap = 1; }
  // одиночный план: тех, кого в кадре нет, прячем, чтобы рука или козырёк не влезли в объектив
  show(h, on) { if ((h._sh ?? 1) === +on) return; h._sh = +on; h.root.traverse(o => o.layers.set(on ? 0 : 3)); const f = h.actor?.face; f?.group.traverse(o => o.layers.set(on ? 0 : 3)); }
  cam(dt, cam) {
    const q = this.q, G = this.G; this.qt += dt; const u = clamp(this.qt / this.qd), e = glide(u, .18, .18), [a, b, c] = q.mv, dir = V().subVectors(q.l, q.p), D = dir.length(); dir.normalize(); const sd = V().crossVectors(dir, UPV).normalize(), p = q.p.clone(); if (q.k === 'est' || q.k === 'two') p.addScaledVector(sd, (e - .5) * a * 2).addScaledVector(dir, e * Math.abs(b)); else p.addScaledVector(dir, -a * e * D * 1.0 * 1).addScaledVector(sd, (e - .5) * b); p.y += (e - .5) * c;
    const l = q.l.clone(); if (q.S && q.k !== 'est' && q.k !== 'two') { const n = this.e(q.S); (q.f0 ||= n.clone()); n.sub(q.f0); const m = n.length(); /* актёр встал или пересел уже после склейки: камера идёт за ним целиком */ if (m > .1) p.addScaledVector(n, clamp((m - .1) / .1)); l.addScaledVector(n, lerp(.75, 1, clamp((m - .06) / .1))); } if (!free(p.x, p.z, .12)) p.copy(q.p); /* человек сдвинулся к объективу: убираем его из кадра и отводим камеру */ for (const h of this.P) { const dx = p.x - h.pos.x, dz = p.z - h.pos.z, r = Math.hypot(dx, dz); if (r > .46 || p.y > h.pos.y + 1.95 || p.y < h.pos.y) continue; if (h !== q.S) this.show(h, 0); const m = (.46 - r) / (r || 1); p.x += (dx || 1) * m; p.z += dz * m; } const s = shotCam(cam.aspect, this.qt + q.seed, [p.x, p.y, p.z], [l.x, l.y, l.z], q.mm, { hand: q.k === 'est' ? .8 : 1.15, seed: q.seed }); cam.position.set(...s.p); G.look.set(...s.l); G.fov = s.fov; G.cut.roll = s.roll; if (q.S) { const f = this.e(q.S); (G.cut.foc ||= V()).lerp(f, 1 - Math.exp(-dt * 6)); }
  }
  // рисующий свет — с дальней от камеры стороны, контровой сзади; днём работает солнце, приборы только помогают
  light(g) {
    const q = this.q, S = q.S, d = this.G.dark, e = this.e(S), p = g.cam.position, fx = V().subVectors(e, p), pr = this.perp(), k = Math.sign(fx.z * pr[0] - fx.x * pr[1]) || 1, w = q.k === 'est' || q.k === 'two' ? .55 : 1;
    rig(g, e, [p.x, p.y, p.z], { key: [k * 46, 24, 2.6, lerp(3.2, 5.8, d) * w, d > .5 ? '#ffd9ad' : '#fff3e6'], rim: [k * -145, 32, 2.3, lerp(2.2, 5.0, d) * w, d > .5 ? '#7fa8ff' : '#fff0de'], fill: [k * -28, 2, 2.2, lerp(.35, .85, d), '#b3c4de'] });
  }
  // реплика: кто говорит, кому, с каким чувством
  async line(i, S, T) {
    const st = this.S, G = this.G, id = st.key(), [w, text] = L[id][i], D = parse(DIR[id]?.[i]), J = (await js(id, []))?.[i], dur = J ? J[1] + .28 : 1 + text.length * .055, A = h => h && (h.actor || null), aS = A(S), aT = A(T), track = (await lips())[id]?.[i]; const first = !this.shotN, k = D.plan || (this.last === 'cu' ? 'ots' : 'cu');
    const mood = Object.keys(D.emo).length ? D.emo : /\?$/.test(text) ? { surprise: .3 } : /!$/.test(text) ? { resolve: .5 } : { resolve: .2 };
    const act = () => { for (const a of this.A) { const h = a.h; if (h === S) { a.look(T || this.lead || (() => this.e(h).add(V(Math.sin(h.yaw) * 3, 0, Math.cos(h.yaw) * 3))), { head: .8 }); a.emo(mood, .3); if (D.off) a.glance([S.pos.x + this.ax[1] * 4, S.pos.y + 1.1, S.pos.z - this.ax[0] * 4], Math.min(1.5, dur * .45), { head: .55 }); if (D.nod) a.nod(1); } else { a.look(S, { head: h === T ? .8 : .7 }); const L2 = { contempt: { resolve: .3 }, anger: { resolve: .4, contempt: .15 }, sad: { sad: .35 }, grin: { smile: .35 }, smile: { smile: .3 }, surprise: { surprise: .25 }, fear: { fear: .3 } }, m = Object.keys(D.emo)[0]; a.emo(L2[m] || { resolve: .15 }, .7); } if (CLIPS.has('talk1')) { const hb = HABIT[this.key(h)] || ['idle_calm']; if (this.wk && h === this.h) { } else if (h === S) { const near = !D.ges && (k === 'cu' || k === 'xcu'), c = D.ges && CLIPS.has(D.ges) ? D.ges : near ? (CLIPS.has(hb[i % 2]) ? hb[i % 2] : null) : CLIPS.has('talk' + (1 + i % 3)) ? 'talk' + (1 + i % 3) : null; /* на крупном плане руки не машут перед объективом */ if (c) a.body(c, { loop: 1, fade: .35, speed: .92 }); } else if (a.was === 1 && CLIPS.has(hb[(i >> 1) % 2])) a.body(hb[(i >> 1) % 2], { fade: .5 }); a.was = h === S ? 1 : 0; } else { const l = h === S ? 'talk' : h === this.h ? null : this.near.find(n => n.h === h)?.lp ?? 'arms'; if (h.loopN !== l) h.setLoop(l); } } };
    // разбивка: длинная реплика — план говорящего, реакция, снова говорящий; первая — общий план
    const Q = []; if (first && k !== 'cu' || k === 'est') { const b = Math.max(Math.min(2.3, dur * .55), Math.min(1.7, dur)); Q.push([0, () => this.cutTo(this.plan('est', S, T), b)]); Q.push([b, () => this.cutTo(this.plan(T ? 'ots' : 'mcu', S, T), dur - b)]); this.last = 'ots'; } else { Q.push([0, () => this.cutTo(this.plan(k, S, T), dur)]); this.last = k; }
    if (T && dur - (Q[1]?.[0] || 0) > 4.2) { const r0 = Q[1] ? Q[1][0] + (dur - Q[1][0]) * .48 : dur * .46, rl = 1.35; Q.push([r0, () => { this.cutTo(this.plan('cu', T, S), rl); aT?.nod(.6); }]); Q.push([r0 + rl, () => this.cutTo(this.plan(k === 'cu' || k === 'xcu' ? 'cu' : 'mcu', S, T), dur - r0 - rl)]); }
    Q.shift()[1](); act(); let t = 0, fin = 0; const c = st.cur; if (Q.length) st.until(dt => { if (fin || c?.dead || !this.on) return true; t += dt; if (t >= Q[0][0]) { const M0 = this.A.map(a => [a, a.trk, a.t0, a.E]); Q.shift()[1](); for (const [a, k, z, E] of M0) { a.trk = k; a.t0 = z; a.E = E; } } return !Q.length; }).catch(() => { }); if (track && aS) aS.say(track, 0); if (text.length > 92 && J) { const pt = text.match(/[^.!?…]+[.!?…]+[»)]?\s*/g) || [text], ch = []; for (const p of pt) { const l = ch[ch.length - 1]; if (l && (l + p).length < 92) ch[ch.length - 1] += p; else ch.push(p); } let sum = 0, tt = 0, k = 0; const at = ch.map(p => { const x = sum / text.length * J[1]; sum += p.length; return x; }); st.until(dt => { if (fin || c?.dead || !this.on) return true; if (k < ch.length && tt >= at[k]) G.ui.sub(WHO[w], ch[k++].trim()); tt += dt; return false; }).catch(() => { }); } try { await st.line(i); } finally { fin = 1; aS?.hush(); }
  }
  update() { if (!this.on || !this.shotN) return; const c = this.G.cut; if (!c) this.end(); else if (c !== this.C && this.C) { this.C = null; for (const a of this.A) { this.show(a.h, 1); a.close(0, 1); } } }
  // шаг актёра вместо обычного обновления персонажа
  step(h, dt, o) { const a = this.on && h.actor && this.A.includes(h.actor) ? h.actor : null; if (!a) return 0; a.update(dt, o); return 1; }
  end() { if (!this.on) return; this.on = 0; this.G.ui.sub_?.classList?.remove('c'); for (const a of this.A) { this.show(a.h, 1); a.close(0, 1); a.trk = null; a.mc.stop(.4); if (a.h.shY) for (const q of ['L', 'R']) a.h.b('aU' + q).position.y = a.h.shY; } this.A = []; this.q = null; this.wk = null; if (this.h) this.h.setLoop(null); }
}
