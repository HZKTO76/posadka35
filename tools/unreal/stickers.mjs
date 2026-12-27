// node tools/unreal/stickers.mjs <каталог> — маски и каталог наклеек для редактора UE.
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createCanvas } from '@napi-rs/canvas';
import { DECALS, drawDecal } from '../../js/decals.js';
import { localWraps } from '../../js/localwraps.js';

const size = 512, tile = 128, columns = 16, rows = 8;
// В wrapeditor.js на борту исходный квадрат 51 см. Для вытянутых рисунков
// используем пропорции их слоёв в ливреях tune.js и localwraps.js.
const dimensions = new Map();
const local = localWraps.flatMap(p => p.l);
for (const { d, sx, sy } of [...local.filter(q => q.z === 'S'), ...local])
  if (!dimensions.has(d)) dimensions.set(d, [sx, sy]);
const sizes = {
  stripe:[4.6,.26], stripe2:[2.3,.65], stripe3:[2.3,.65], check:[.55,.55],
  speed:[2.9,.46], torn:[2.3,.85], wave:[2.5,.95], dots:[.8,.5],
  t_low:[.8,.3], t_pos:[.52,.44], t_35:[.44,.44], t_kh:[.95,.75],
  t_reg:[.34,.3], t_garage:[.78,.5], t_grip:[1,.8],
  b_sarai:[.62,.5], m_side:[2.2,.92], m_up:[1.5,1.25], m_spark:[.9,.5], m_claw:[.5,.42],
  n_lanes:[1.5,.88], n_35:[.46,.46], n_north:[.88,.47], n_check:[.7,.42],
  n_mark:[.16,.18], n_fox:[1.22,1.04], r_sever:[.92,.206], r_port:[.246,.206],
  r_plate:[.243,.345], r_beam:[.251,.126], r_pit:[.63,.073]
};

export async function writeStickers(dir) {
  if (DECALS.length > columns*rows) throw Error('Не хватает ячеек в атласе наклеек');
  const pixels = Buffer.alloc(size*size*DECALS.length);
  const stamp = createCanvas(size,size), g = stamp.getContext('2d');
  const atlas = createCanvas(tile*columns,tile*rows), ui = atlas.getContext('2d');
  ui.imageSmoothingQuality = 'high';
  const stickers = DECALS.map(({id,n:name,g:group,lettering},i) => {
    g.clearRect(0,0,size,size);
    drawDecal(g,id,size,'#ffffff');
    const rgba = g.getImageData(0,0,size,size).data;
    const offset = i*size*size;
    let coverage = 0;
    for (let j=0; j<size*size; j++) {
      const alpha = rgba[j*4+3];
      pixels[offset+j] = alpha;
      coverage += alpha;
    }
    if (!coverage) throw Error('Пустая наклейка: '+id);
    // Два прозрачных пикселя по краям каждой плитки для фильтрации в меню.
    ui.drawImage(stamp,i%columns*tile+2,Math.floor(i/columns)*tile+2,tile-4,tile-4);
    const [width,height] = dimensions.get(id) ?? sizes[id] ?? [.51,.51];
    // См. layer() в tune3d.js. Правый борт отражает рисунок, но не номер и текст.
    return {id,name,group,lettering:group==='Надписи'||!!lettering,width,height};
  });
  // У градиента «Заря» округление при уменьшении меняет белый цвет полутонов.
  ui.globalCompositeOperation = 'source-in';
  ui.fillStyle = '#fff';
  ui.fillRect(0,0,atlas.width,atlas.height);
  for (const sub of ['runtime','textures']) mkdirSync(join(dir,sub),{recursive:true});
  writeFileSync(join(dir,'runtime','stamps.bin'),pixels);
  writeFileSync(join(dir,'textures','t_stamps.png'),atlas.toBuffer('image/png'));
  writeFileSync(join(dir,'textures','t_clear.png'),createCanvas(4,4).toBuffer('image/png'));
  return stickers;
}

if (process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)) {
  if (!process.argv[2]) throw Error('Укажи каталог выгрузки');
  const dir = resolve(process.argv[2]);
  const stickers = await writeStickers(dir);
  writeFileSync(join(dir,'stamps.json'),JSON.stringify(stickers,null,2));
  console.log('Наклейки UE',stickers.length,dir);
}
