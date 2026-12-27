// c++ -std=c++20 -O2 unreal/Tests/Power.cpp -o power
// node tools/test/unreal-performance.mjs ./power
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';

// При загрузке tune.js проверяет наличие редактора винила. DOM для mods не нужен.
globalThis.document = {};
const { PERF, HAND, LV, mods } = await import('../../js/tune.js');
delete globalThis.document;
assert.equal(PERF.length,19);
assert.equal(HAND.length,17);

const cases = [];
const levels = n => PERF.map(() => n);
const tune = n => HAND.map(() => n);
function sample(label, level, sliders, adjust=false, pose=[0,0,0,0], aero=0, angle=.5) {
  const [cf,cr,tf,tr] = pose;
  const perf = Object.fromEntries(PERF.map(({id},i) => [id,level[i]]));
  const parts = { spoiler:aero&1, fcanard:aero&2, rcanard:aero&4, splitter:aero&8, diffuser:aero&16 };
  const wing = parts.spoiler ? .10+.30*angle : 0;
  const canards = (parts.fcanard ? .06 : 0)+(parts.rcanard ? .05 : 0)+
                  (parts.splitter ? .05 : 0)+(parts.diffuser ? .05 : 0);
  const input = [+adjust,...level,...sliders,cf*.20,cr*.20,tf*8.5,tr*8.5,wing,canards];
  const hand = {}, expected = {};
  for (const [i,h] of HAND.entries()) {
    // В UE ползунки дискретны. Как и std::lround, половинки округляем от нуля.
    const x = sliders[0]*(h.m??0);
    const v = adjust && h.m ? Math.sign(x)*Math.round(Math.abs(x)) : sliders[i];
    const open = !h.need || perf[h.need]>0;
    hand[h.id] = (v+10)/20;
    expected[h.id+'.open'] = +open;
    expected[h.id+'.value'] = open ? v/10 : 0;
  }
  const m = mods({perf,hand,stance:{cf,cr,tf,tr},parts,spoilerAng:angle});
  // Здесь учитываем единицы C++ и объединённые множители. В JS отсутствие
  // баллона проверяет game.js перед впрыском, в UE сам множитель равен нулю.
  Object.assign(expected,{
    engine:m.pwr/1.62, fd:3.9*m.fd, shift:m.shift, grip:m.grip*m.mu,
    gf:m.gf, gr:m.gr, trac:m.trac, diff:m.diff, lock:m.lock, lc:m.lc, tc:m.tc,
    steer:m.steer, range:m.range, stab:m.stab, cs:m.cs, bds:m.bds, brk:m.brk,
    abs:m.abs, bias:m.bias, hb:m.hb, k:m.k, z:m.z, bar:m.bar, df:m.df, drag:m.drag,
    nitrous:perf.nitro ? m.nosP : 0, seconds:4*m.nosD, recharge:m.nosR/28
  });
  cases.push({label,input:input.join(' '),expected});
}

for (let l=0;l<=3;l++) {
  sample('уровень '+l,levels(l),tune(0));
  for (const [i,p] of PERF.entries()) {
    const parts=levels(0);
    parts[i]=l;
    sample(p.id+' '+l,parts,tune(10));
  }
}
for (let v=-10;v<=10;v++) {
  for (const [i,h] of HAND.entries()) {
    const t=tune(0);
    t[i]=v;
    sample(h.id+' '+v,levels(3),t,i===0);
    if (h.need || !i) sample(h.id+' штатный '+v,levels(0),t,i===0);
  }
}
// Смешиваем уровни, давление, колею, развал, крыло и четыре аэродинамических элемента.
let seed=35;
function next(n) {
  seed=(Math.imul(1664525,seed)+1013904223)>>>0;
  return Math.floor(seed*n/2**32);
}
for (let i=0;i<256;i++) {
  sample('комбинация '+i,PERF.map(()=>next(4)),HAND.map(()=>next(21)-10),
         i%3===0,Array.from({length:4},()=>next(21)/20),i%32,next(21)/20);
}
const file=process.argv[2] || './power';
const result=spawnSync(file,['--dump'],{
  input:cases.map(c=>c.input).join('\n')+'\n',encoding:'utf8',maxBuffer:4*1024*1024
});
if (result.error) throw result.error;
assert.equal(result.status,0,result.stderr);
const rows=result.stdout.trimEnd().split(/\r?\n/);
assert.equal(rows.length,PERF.length+HAND.length+cases.length);
let row=0;
for (const p of PERF) {
  const [id,title,power,...stages]=rows[row++].split('\t');
  assert.deepEqual([id,title,+power,...stages],[p.id,p.n,p.pw??0,...(p.l??LV)],p.id);
}
for (const h of HAND) {
  const [id,title,left,right,need,mix]=rows[row++].split('\t');
  const requires=h.need ? PERF.findIndex(p=>p.id===h.need) : -1;
  if (h.need) assert(requires>=0,h.id);
  assert.deepEqual([id,title,left,right,+need,+mix],[h.id,h.n,h.a,h.b,requires,h.m??0],h.id);
}
let checks=0;
for (const {label,expected} of cases) {
  const actual=rows[row++].trim().split(/\s+/).map(Number);
  const entries=Object.entries(expected);
  assert.equal(actual.length,entries.length,label);
  for (const [i,[key,value]] of entries.entries()) {
    assert(Math.abs(actual[i]-value)<1e-11,label+' '+key+' UE '+actual[i]+' JS '+value);
    checks++;
  }
}
console.log('Каталог и коэффициенты UE совпали с tune.js, узлов',PERF.length,'ползунков',HAND.length,
            'конфигураций',cases.length,'числовых проверок',checks);
