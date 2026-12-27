// Проверка планов для обеих сторон машины. Запуск из корня: node tools/test/unreal-views.mjs
import assert from 'node:assert/strict';
import { SLOTS } from '../../js/tune3d.js';
import { catalogView, wheelViews } from '../unreal/views.mjs';

let count = 0;
for (const { id, o, view } of SLOTS) {
  const original = structuredClone(view);
  for (const i of o.keys()) {
    const a = catalogView(id,i,view), b = catalogView(id,i,view,1);
    assert.deepEqual(a,catalogView(id,i,view,-1));
    assert.deepEqual(a,JSON.parse(JSON.stringify(a)));
    assert.equal(a.t.length,3);
    assert([a.yaw,a.pitch,a.dist,...a.t,a.duration].every(Number.isFinite));
    assert(a.dist > 0 && a.yaw < 0 && a.duration >= 0);
    assert.notEqual(a.t,view.t);
    const fixed = id === 'kit' || (id === 'exhaust' && i === 6);
    assert.deepEqual(b,{...a,yaw:fixed ? a.yaw : -a.yaw},id + ' ' + i);
    if (!['mirror','exhaust'].includes(id)) assert.deepEqual(a,catalogView(id,0,view));
    count++;
  }
  assert.deepEqual(view,original,id);
}

// Контрольные планы браузерного гаража в порядке yaw, pitch, dist, t, duration.
function check(id, i, expected) {
  const v = catalogView(id,i,SLOTS.find(s => s.id === id)?.view);
  const actual = [v.yaw,v.pitch,v.dist,...v.t,v.duration];
  assert(actual.every((n,k) => Math.abs(n-expected[k]) < 1e-6),id + ' ' + i + ' ' + actual);
}
check('headlight',0,[-.41,.093,2.32,.18,.667,2.02,.85]);
check('taillight',0,[-2.72,.112,2.10,.14,.746,-2.04,.85]);
check('rbumper',0,[-2.67,-.038,6.12,0,.741,0,.61]);
check('spoiler',0,[-2.6,.28,3,0,1.4,-1.8,0]);
for (const i of [0,1,4]) check('mirror',i,[-2.49,.01,.805,.936,1.044,.63,0]);
check('mirror',2,[-.829,.165,.774,.921,1.05,.635,0]);
check('mirror',3,[-2.36,.01,.86,.838,1.032,1.37,0]);
check('mirror',5,[-2.548,.054,.635,.905,1.04,.55,0]);
for (const i of [0,1,2,3,5]) check('exhaust',i,[-2.63,-.119,2.77,0,.375,-1.95,.73]);
check('exhaust',4,[-1.8,-.021,2.01,.79,.328,-.71,.73]);
check('exhaust',6,[-2.61,.043,3.54,.22,.91,-1.93,.73]);
for (const id of ['rims','rimf','disc','caliper']) check(id,0,[-1.03,.055,1.32,.7839762,.312,1.275,.56]);
check('rimr',0,[1.03-Math.PI,.055,1.32,.7851932,.312,-1.155,.56]);
check('tyre',0,[-.857,.062,1.52,.7839762,.31,1.275,.8]);
for (const id of ['rims','tyre','disc','caliper','rimFace','rimLip','rimSize']) {
  const [front,rear] = wheelViews(id);
  const size = id === 'rimSize', tyre = id === 'tyre';
  const kind = size ? 'wsize' : tyre ? 'tyre' : 'rims';
  assert.deepEqual(front,catalogView(kind,0,{t:[0,0,1.275]}));
  assert.deepEqual(rear,catalogView(kind,0,{t:[0,0,-1.155]}));
  assert.equal(front.duration,tyre ? .8 : size ? .43 : .56);
  assert.equal(rear.duration,front.duration);
  assert(Math.abs(front.yaw+rear.yaw+Math.PI) < 1e-10);
  assert(Math.abs(front.t[2]-rear.t[2]-2.43) < 1e-10);
  front.t[0] += .094;
  assert(Math.abs(front.t[0]-.8779762) < 1e-6);
  assert(Math.abs(wheelViews(id)[0].t[0]-.7839762) < 1e-6);
}
assert.throws(()=>wheelViews('hood'),RangeError);
console.log('Ракурсы UE проверены на обоих бортах, узлов',SLOTS.length,'вариантов',count);
