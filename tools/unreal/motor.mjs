// node tools/unreal/export.mjs --motor-only после первого полного экспорта.
// Берём старые номера MI, чтобы не переписывать другие детали и город.
import fs from 'node:fs';
import path from 'node:path';
import { Car } from '../../js/car.js';
import { DET } from '../../js/carmodel.js';
import { motorParts } from './custom.mjs';
import { Writer } from './mesh.mjs';
import { writeStance } from './stance.mjs';

export async function writeMotorMeshes(temp,materials,custom) {
  const detail = DET.v;
  try {
    DET.v = 1;
    const writer = new Writer(temp,{mats:{}});
    writer.materials = materials.slice();
    materials.forEach((m,i)=>writer.ids.set(JSON.stringify(m),i));
    const color = custom.menu.find(s=>s.id==='color').options[0].color;
    const model = new Car('sarai',{hero:true,rims:'steel',color:'#'+color},true);
    writer.markPaint(model.paint);
    const engine = await motorParts(model,(name,root)=>{
      root.updateMatrixWorld(true);
      if (writer.model(name,root)!==name) throw Error('Пустая сетка '+name);
      return name;
    });
    if (writer.materials.length!==materials.length || fs.readdirSync(path.join(temp,'textures')).length)
      throw Error('Добавились материалы или текстуры. Нужен полный экспорт');
    return {motor:engine.motor,stats:writer.stats};
  } finally {
    DET.v = detail;
  }
}

export async function rebuildMotor(dir) {
  const read = file => JSON.parse(fs.readFileSync(path.join(dir,file),'utf8'));
  const world = read('runtime/world.json'), stats = read('stats.json'), materials = read('materials.json');
  const car = world.vehicles[0], {custom} = car;
  const hood = custom.slots.find(s=>s.id==='hood')?.options[6];
  if (car.type!=='sarai' || hood?.mesh!=='mod_hood_6' || !stats[hood.mesh])
    throw Error('В экспорте нет исходного моторного отсека «Сарая»');
  const temp = fs.mkdtempSync(path.join(dir,'.motor-'));
  try {
    const engine = await writeMotorMeshes(temp,materials,custom);
    custom.motor = engine.motor;
    Object.assign(stats,engine.stats);
    // Новые сетки читаем из временного каталога, остальные — из готового пакета.
    writeStance(temp,car,name=>Object.hasOwn(engine.stats,name) ? temp : dir);
    fs.writeFileSync(path.join(temp,'runtime/world.json'),JSON.stringify(world));
    fs.writeFileSync(path.join(temp,'stats.json'),JSON.stringify(stats));
    // Не публикуем ссылки на сетки до их записи. Каждый файл заменяем через
    // rename в пределах того же диска только после всех проверок и расчётов.
    const files = Object.keys(engine.stats).map(name=>'meshes/'+name+'.p35');
    for (const file of [...files,'runtime/stance.bin','stats.json','runtime/world.json'])
      fs.renameSync(path.join(temp,file),path.join(dir,file));
    console.log('Моторный отсек:',files.length,'моделей. Материалы не изменены');
  } finally {
    fs.rmSync(temp,{recursive:true,force:true});
  }
}
