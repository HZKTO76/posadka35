// Проверка редактора и координат кнопок на выгруженном наборе наклеек.
import {readFileSync} from 'node:fs';
import {spawnSync} from 'node:child_process';
const file = process.argv[3] || 'unreal/Content/PosadkaData/runtime/world.json';
const stamps = JSON.parse(readFileSync(file)).vehicles[0].custom.stickers;
const input = stamps.map(s=>[s.id,+s.lettering,s.width,s.height,s.group,s.name].join('\t')+'\n').join('');
if (process.argv[2]==='--fixture') process.stdout.write(input);
else {
  const run = spawnSync(process.argv[2]||'./stickers',[],{input,stdio:['pipe','inherit','inherit']});
  if (run.error) throw run.error;
  process.exitCode=run.status??1;
}
