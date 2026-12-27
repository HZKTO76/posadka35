// node tools/test/unreal-fleet-ride.mjs ./Ride [PosadkaData] [номер модели файл_команд]
// Без аргументов модели проверяет все 20 дополнительных кузовов. Для рендера
// выдаёт 26 значений в строке, совместимых с tools/unreal/garage_review.py.
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {readFileSync, writeFileSync, mkdtempSync, rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';

const [test,dir='unreal/Content/PosadkaData',model,commands]=process.argv.slice(2);
assert(test && (!!model===!!commands),'Передайте путь к Ride и при необходимости номер модели с файлом команд');
const data=join(dir,'runtime');
const {vehicles}=JSON.parse(readFileSync(join(data,'world.json')));
const axles=vehicles.slice(1).map(car=>[1,3].flatMap(i=>car.wheels[i].position).join(' '));
const schema=execFileSync(process.execPath,[
  fileURLToPath(new URL('unreal-style.mjs',import.meta.url)), '--fixture',dir,'--layers'
]);
function trace(id,file) {
  return execFileSync(test,['--layers','--fleet',join(data,'stance.bin'),id,...axles,file],
    {input:schema,encoding:'utf8'});
}
if(model) {
  process.stdout.write(trace(model,commands));
} else {
  const tmp=mkdtempSync(join(tmpdir(),'p35-stance-'));
  try {
    // От общего плана к аркам через Tab. Возврат к общему и сравнение с заводом.
    const file=join(tmp,'shots.txt');
    writeFileSync(file,[
      '1.4 170 0 0 0 0 0 0 0 0 0',
      ...Array.from({length:6},(_,i)=>'1.4 81 1 5 8 9 12 '+i+' 0 0 0'),
      '1.4 81 1 5 8 9 12 4 0 0 1',
      '1.4 81 1 5 8 9 12 4 1 0 1',
      '1.4 81 1 5 8 9 12 5 0 0 1',
      '1.4 81 1 5 8 9 12 0 0 0 1',
      '2.0 81 1 5 8 9 12 0 0 1 0',
    ].join('\n'));
    const distance=(a,b)=>Math.hypot(...a.map((n,i)=>n-b[i]));
    const drops=new Set();
    for(let id=1;id<=20;++id) {
      const frames=trace(id,file).trim().split('\n').map(line=>line.split(' ').map(Number));
      assert.equal(frames.length,12);
      for(const a of frames) {
        assert.equal(a.length,26);
        assert(a.every(Number.isFinite) && a[7]>45 && a[7]<75);
        assert(a[3]>30 && a[2]>130,'Камера вошла в кузов '+id);
        for(const k of [10,18]){
          assert(Math.abs(a[k]+a[k+4])<1e-5 && Math.abs(a[k+1]-a[k+5])<1e-5);
          assert(Math.abs(a[k+2]+a[k+6])<1e-5);
        }
      }
      const first=frames[0];
      assert.equal(first[8],0);
      for(const shot of frames.slice(1,7)) {
        assert.deepEqual(shot.slice(1,8),first.slice(1,8),'Смена шкалы сдвинула общий план');
        assert(shot[8]>0 && shot[8]<8.91);
      }
      drops.add(Math.round(frames[6][8]*10));
      const [front,steering,rear,side,stock]=frames.slice(7);
      assert(front[1]>200 && rear[1]<-200 && Math.abs(side[1])<1);
      assert(steering[13]>0 && steering[17]>steering[13]);
      assert(distance(first.slice(1),stock.slice(1))<.01,'Отмена не вернула позу и камеру '+id);
    }
    assert(drops.size>=4,'Не учитываются различия арок');
    console.log('Подвеска 20 моделей, 240 поз, общий план, обе арки, выворот, профиль и сравнение');
  } finally {
    rmSync(tmp,{recursive:true,force:true});
  }
}
