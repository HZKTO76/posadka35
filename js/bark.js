// Реплики Царёва по ходу игры. Половина — его собственные фразы, вырезанные из треков, остальное досказано клоном голоса.
// Говорит редко и к месту: одна и та же фраза не повторяется, пока не прошли все подходящие
import { pick, rnd } from './util.js';
import { W } from './world.js';
import { L as LN, WHO, TS, TC } from './lines.js';
const D2 = (a, b, c, d) => Math.hypot(a - c, b - d);
export class Bark {
  constructor(G) { this.G = G; this.t = 9; this.was = new Map(); this.o = {}; this.q = null; this.seen = {}; }
  free() { const G = this.G, S = G.snd; return !G.cut && !G.ending && !G.paused && !S.radio.talk && !(S.vplay > (S.c?.currentTime || 0)) && !(G.yard?.lt > 0); }
  // k — ключ или список; gap — сколько молчать после; now — не ждать общей паузы
  say(k, { gap = rnd(13, 26), now = 0, d = 0, p = 1 } = {}) {
    if (Math.random() > p || !now && this.t > 0) return 0; if (d) { this.q = { k, t: d, gap }; this.t = Math.max(this.t, d + .1); return 1; } if (!this.free()) return 0;
    const a = [].concat(k).filter(q => TS[q] || q[0] === '#' || TC[q.slice(1)]), T = this.G.time || 0, L = Math.min(...a.map(q => this.was.get(q) ?? -1e9)), c = a.filter(q => (this.was.get(q) ?? -1e9) <= L + 1); const q = pick(c.length ? c : a); if (!q || T - (this.was.get(q) ?? -1e9) < 60 && !now) return 0; this.was.set(q, T); this.t = gap; const S = this.G.snd;
    if (q[0] === '#') { const i = +q.slice(1), [w, t] = LN.s[i]; S.say('s', i, { radio: w === 'p' }); this.G.ui.sub(WHO[w], t, 2.6); return 2.6; }
    if (q[0] === '$') { const t = TC[q.slice(1)], l = 1.1 + t.length * .062; S.say('tr', q.slice(1), { v: 1 }); this.G.ui.sub(WHO.c, t, l); return l; }
    S.say('ts', q, { v: 1 }); const l = 1.1 + TS[q].length * .062; this.G.ui.sub(WHO.c, TS[q], l); return l;
  }
  // один раз за поездку, за день или за сеанс
  once(id, k, o) { if (this.seen[id]) return 0; const r = this.say(k, o); if (r) this.seen[id] = 1; return r; }
  hello() { const n = new Date(), m = n.getMonth(), d = n.getDate(); return m === 11 && d > 19 ? 'snast' : m === 0 && d < 11 ? 'snov' : null; }
  // о треках: редко, только в свободной езде, каждый трек — один раз, пока не прокомментировал остальные
  music(dt, c, o, L, M) {
    const R = this.G.snd.radio, C = R.st === 'play' ? R.cur : null, on = C && c && !R.o_ && R.v > .3, n = on ? C.n : 0, k = this.ms ||= { t: 40, d: new Set(), w: 0 }; k.t -= dt; k.ex = c ? 0 : (k.ex || 0) + dt;
    if (n && n !== k.n) { k.n = n; k.w = TC[n] && !k.d.has(n) ? rnd(10, 24) : rnd(30, 70); k.own = !k.d.has(n); } if (k.w > 0 && n && (k.w -= dt) <= 0) k.ok = 14; else if (k.ok > 0) k.ok -= dt;
    if (k.tk && !R.talk && n && C.t < 40 && !M) this.djT = .5; k.tk = R.talk; if (this.djT > 0 && (this.djT -= dt) <= 0 && k.t < 0 && !k.dj && Math.random() < .4 && this.say('$dj', { now: 1 })) { k.dj = 1; k.t = 120; return; }
    if (M || L) return; if (!c && o.c && R.cur && R.v > .1 && k.t < 60 && !k.bye) { if (this.say('$bye', { now: 1, d: 1.6, p: .5 })) { k.bye = 1; k.lc = o.c; } } if (!c && o.c) k.lc = o.c;
    if (c && !o.c && c === k.lc && k.away > 25 && R.cur && !k.hi && Math.random() < .5) { k.hi = 1; this.say('$hi', { now: 1, d: 1.4 }); } k.away = c ? 0 : k.ex;
    if (k.ok > 0 && k.t < 0 && n && this.t <= 0 && this.free()) { k.ok = 0; const own = k.own && (n !== 7 || c.speedAll() > 20); if (Math.random() > (own ? .75 : .3)) return; if (this.say(own ? '$' + n : ['$mix', '$bas', '$mom'])) { k.t = rnd(90, 150); if (own) { k.d.add(n); if (k.d.size > 17) k.d.clear(); } } }
  }
  // во что въехал: столб, дерево, дом, поезд — запоминаем до конца удара
  hit(o) { if (o) this.ho = o; }
  crash(dv, c) {
    if (dv < 6) return; const S = c.soft, o = this.ho; this.ho = null; let k; if (o?.train) k = 'poezd'; else if (c.up < .3) k = 'flip'; else if (c.hp <= 0 || c.dead) k = 'dead'; else { k = ['dent', 'dent2']; if (S?.lost?.('bumper')) k.push('bamper', 'bamper2'); if (S?.lost?.('hood')) k.push('kapot'); if (S?.gl > .45) k.push('steklo'); if (o?.pole) k.push('stolb', 'stolb'); else if (o?.tree) k.push('derevo', 'derevo'); else if (o && !o.t && !o.brk && Math.min(o.hx, o.hz) > 2) k.push('dom'); if (dv > 15) k.push('huzhe', 'perezh', 'perezh'); }
    this.say(k, { now: 1, d: 1.7 });
  }
  smash(f) { const k = f?.k || ''; this.say(/sign/.test(k) ? 'znak' : /bin|dump|barrel/.test(k) ? 'urna' : /bench/.test(k) ? 'lavka' : f?.fx ? 'zabor' : 'zabor', { d: 1.1, p: .6 }); }
  stat(k, n) { if (k === 'peds') this.say(this.G.pl.car ? ['otkuda', 'zhivoi', 'ped'] : 'sorry', { now: 1, d: .9 }); else if (k === 'style' && n > 60) this.say(['bokom', 'rezinu', 'ponimayu'], { d: .4 }); }
  // мгновенные события по изменению состояния
  sudden(c, P, G, set) {
    const S = G.S, h = P.h, k = {}; k.sunk = set('sunk', !!c?.sunk); k.smoke = c && set('smk' , c.hp < 45 ? 1 : 0); k.tape = set('tape', S.tapes.length); k.money = set('money', S.money); k.m = set('m', S.m); k.cmb = set('cmb', P.cmbT > 0 ? 1 : 0); k.rag = set('rag', h.rag ? (P.thrT > 0 ? 2 : 1) : 0); k.hp = set('php', Math.round(P.hp)); k.car = set('car', c);
    if (k.sunk?.[1]) return [['podvod', 'kubena'], 1.2]; if (k.tape) return k.tape[1] > k.tape[0] ? ['kasseta', .6] : null; if (k.m) return k.m[1] === k.m[0] + 1 ? ['ponimayu', 6, .8] : null;
    if (k.rag && !k.rag[1]) return [k.rag[0] === 2 ? 'podyshat' : 'koleni', 1]; if (k.cmb?.[1]) return [['naprosil', 'bezruk'], .5]; if (P.mode === 'foot' && !h.rag && k.hp && k.hp[1] < k.hp[0] - 3 && P.cmbT > 0) return ['kurtka', .1, .5];
    if (k.smoke && !k.car && c === G.hero) return k.smoke[1] ? ['dymit', 3.4] : ['novaya', 1.2]; if (k.money && k.money[1] >= k.money[0] + 100) return ['benzin', 1.5, .5];
  }
  update(dt) {
    const G = this.G, P = G.pl, c = P.mode === 'car' ? P.car : null, o = this.o, mine = c && c === G.hero, L = G.police.lvl, sp = c ? c.speedAll() : 0, M = G.story?.cur; this.t -= dt; G.time = (G.time || 0) + dt;
    if (this.q) { this.q.t -= dt; if (this.q.t <= 0) { if (this.free()) { const q = this.q; this.q = null; this.say(q.k, { gap: q.gap, now: 1 }); } else if (this.q.t < -4) this.q = null; } }
    // погоня: сначала рация, следом он сам
    if (L && !o.L) { if (this.say(['#5', '#6'], { now: 1, gap: 7 })) this.q = { k: ['dvoriki', 'problem', 'dvoriki', 'zabud'], t: 4.2, gap: 16 }; } else if (!L && o.L && !M) this.say('#7', { now: 1, gap: 9 }); o.L = L;
    const day = Math.floor((G.time || 0) / 900), h = P.h, set = (id, v) => { const w = o[id]; o[id] = v; return w !== undefined && w !== v ? [w, v] : null; };
    // то, что случилось только что: ждём первой свободной секунды, но не дольше четырёх
    { const s = this.sudden(c, P, G, set); if (s) this.say(s[0], { now: 1, d: s[1] ?? .8, p: s[2] ?? 1 }); }
    this.music(dt, c, o, L, M);
    if (this.t > 0 || !this.free()) { o.c = c; o.dr = c?.dropT; o.rd = G.snd.radio.i; return; }
    if (c && !o.c) { if (mine) this.once('drive', ['gorod', 'dvizh'], { d: 1.8 }); else if (!c.cop) this.say(['steal', 'marshrut'], { d: 1.5, p: .8 }); this.seen.fast = 0; }
    if (!c && o.c && G.wet > .5 && G.g.rain > .3) this.once('rain', 'rain', { d: 1 });
    if (c && !L && !M) {
      if (mine && o.c === c && o.dr !== undefined && c.dropT > .085 && o.dr <= .085) this.say(['pnevma', 'stelim'], { d: .7 }); else if (sp > 27 && c.contact > 2) { if (!this.seen.fast) { if (this.say('sotka')) this.seen.fast = 1; } }
      else if (mine && c.scrape > .03 && Math.random() < dt * 8) this.say(['#0', '#1', 'kochki']); else if (c.airT > .45) this.say(['#4', 'letim']); else if (mine && c.drop > .08 && sp > 6 && sp < 16) { this.lowT = (this.lowT || 0) + dt; if (this.lowT > 14) { this.lowT = 0; this.say(['stelim', 'dvizh', 'bit', 'gost'], { p: .6 }); } }
      if (sp < 1 && G.train?.g.visible && G.snd.trD < 90) this.once('train' + (G.day | 0), 'train');
      if (mine) for (const f of Object.values(G.fc || {})) if (!f.off_ && f.drv && D2(f.pos.x, f.pos.z, c.pos.x, c.pos.z) < 26) { this.once('nashi', 'nashi'); break; }
    } else if (c && mine && c.scrape > .03 && Math.random() < dt * 5) this.say(['#0', '#1']); else if (c && c.airT > .45) this.say('#4');
    if (!c && !M) { const s = W.poi?.школа; if (s && D2(s.x, s.z, G.eye.x, G.eye.z) < 26 && G.hour > 7 && G.hour < 15) this.once('school', 'shkola'); if (G.g.night > .7 && !L && G.roadD > 40) this.once('dark', 'temno'); }
    if (c && c.up < .25 && c.speedAll() < 1.5) { if ((this.fl = (this.fl || 0) + dt) > 1) { this.fl = -40; this.say('flip', { now: 1 }); } } else if (!(this.fl < 0) || c?.up > .8) this.fl = 0;
    if (c && !L && !M) {
      const f = c.speed, wx = G.wx; if (f < -7 && (this.rv = (this.rv || 0) + dt) > 1.6) { this.rv = 0; this.say('zadom', { p: .6 }); } else if (f > -4) this.rv = 0;
      if (sp < 3 && c.slip > 5 && c.thr > .9) { if ((this.bo = (this.bo || 0) + dt) > 1.4) { this.bo = 0; this.say('greem'); } } else this.bo = 0;
      if (sp > 12 && G.wet > .6 && c.slip > 6) this.say('poplyli', { p: .25 }); if (c.off && sp > 6 && G.wet > .5) this.once('mud' + day, 'gryaz');
      if (sp < .5 && !c.thr) { if ((this.id = (this.id || 0) + dt) > 45) { this.id = 0; this.say(G.armOn ? 'shlagbaum' : ['stoim', 'skuchno', 'nikto']); } } else this.id = 0;
      if (G.armOn && sp < 1 && W.crossing && D2(W.crossing.x, W.crossing.z, c.pos.x, c.pos.z) < 40) this.once('arm' + day, ['shlagbaum', 'train']);
      if (sp > 8) { if (G.g.night > .75) this.once('night' + day, 'noch'); if (wx === 'storm') this.once('storm' + day, 'groza'); if (G.g.mist > .6) this.once('fog' + day, 'tuman'); }
      let cop = 0, near = 0; for (const q of G.cars) { if (q === c || q.off_) continue; const dx = q.pos.x - c.pos.x, dz = q.pos.z - c.pos.z, d = Math.hypot(dx, dz); if (d > 26) continue; if (q.cop && !q.dead) cop = 1; const rv = Math.hypot(q.v.x - c.v.x, q.v.z - c.v.z); if (d < 3.6 && rv > 19) near = 1; if (G.inp.horn && q.civ && d < 13 && q.speedAll() < 2 && sp < 4 && dx * c.fwd.x + dz * c.fwd.z > d * .8) this.say('zelenee', { now: 1, d: .5, p: .5 }); }
      if (cop && sp > 3) this.once('cop' + day, 'rovno'); if (near) this.nm = 1.2; else if (this.nm > 0 && (this.nm -= dt) <= 0 && !c.crashing && !(c.crashT > 0)) this.say('poznak');
    } else if (!c && !M) { if (h.sp > 3.4) { if ((this.rn = (this.rn || 0) + dt) > 16) { this.rn = 0; this.say('peshkom'); } } else this.rn = Math.max(0, (this.rn || 0) - dt); }
    if (G.g.snow > .35) this.once('snow', 'zima'); if (o.rd !== undefined && o.rd !== G.snd.radio.i && c && !G.snd.radio.cur) this.once('mute', 'rep', { d: .8 });
    o.c = c; o.dr = c?.dropT; o.rd = G.snd.radio.i;
  }
}
