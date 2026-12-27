// node tools/unreal/wraps.mjs <каталог> — отдельная выгрузка атласов, карточек и slot.json.
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createCanvas } from '@napi-rs/canvas';
import { wrapPictures, wrapView, wrapViews } from '../../js/livery.js';

const descriptions = {
  'Без винила':'Снять рисунок. Цвет эмали и покрытие сохранятся.',
  'Сарай № 35':'Синие и оранжевые полосы проходят через крышу, капот и оба бампера.',
  'Посадка 35':'Оранжевые полосы и стартовый номер 35 на обоих бортах.',
  'Шашечки':'Чёрные шашки между золотистыми полосами и надпись «Низко плывём».',
  'Огонь из-под капота':'Красно-оранжевые языки пламени на капоте и дверях.',
  'Харовская зима':'Синий узор со снежинками на бортах и крупная снежинка на капоте.',
  'Гаражный дрифт':'Чёрные, розовые и бирюзовые полосы с эмблемой гаража Дюши.',
  'Кубена':'Два оттенка синего на волнах вдоль бортов и поперёк капота.',
  'Северная лиса':'Клубная эмблема на капоте, тёмно-синие полосы и номер 35.',
  'Ралли Харовска':'Стартовый номер на крыше и дверях. На капоте знак экипажа.',
  'Вечер на Кубене':'Закат над рекой, силуэты деревьев и отблески на воде.'
};

async function presets() {
  // В автономном CLI у tune.js нет браузерной загрузки шрифтов.
  const standalone = !('document' in globalThis);
  if (standalone) globalThis.document = {};
  try {
    const { LIVS, Tuner, T3 } = await import('../../js/tune.js');
    if (!T3.drawWrap) throw Error('Не удалось загрузить js/tune3d.js');
    return { items:[{n:'Без винила',l:[]},...LIVS], t:{ c:T3.DEF, wrapPreview:Tuner.prototype.wrapPreview } };
  } finally {
    if (standalone) delete globalThis.document;
  }
}

// livery.js рисует в координатах 192×144 и читает участки атласа в единицах 1/256.
// Масштабируем сами операции, чтобы не растягивать готовую маленькую картинку.
function card(width,height) {
  const canvas = createCanvas(width*4,height*4);
  const g = canvas.getContext('2d');
  const transform = g.setTransform.bind(g), draw = g.drawImage.bind(g);
  g.imageSmoothingQuality = 'high';
  g.scale(4,4);
  g.setTransform = (...args) => transform(...args.map(v=>v*4));
  g.drawImage = (atlas,x,y,w,h,...dst) => {
    const scale = atlas.width/256;
    draw(atlas,x*scale,y*scale,w*scale,h*scale,...dst);
  };
  return canvas;
}

function downsample(card) {
  const canvas = createCanvas(card.width/2,card.height/2);
  const g = canvas.getContext('2d');
  g.imageSmoothingQuality = 'high';
  g.drawImage(card,0,0,canvas.width,canvas.height);
  return canvas;
}

export async function writeWraps(dir) {
  const { items,t } = await presets();
  const { DMAP } = await import('../../js/decals.js');
  const textures = join(dir,'textures');
  mkdirSync(textures,{recursive:true});
  const atlas = createCanvas(2048,2048);
  const render = wrapPictures({t,el(tag,{width,height}) {
    if (tag!=='canvas') throw Error('Неизвестный элемент карточки: '+tag);
    return width===256 ? atlas : card(width,height);
  }});
  const options = items.map(({n:name,l:layers},i)=>{
    // wrapPreview регистрирует текстовые слои t:... перед вызовом drawWrap.
    const preview = downsample(render(layers));
    for (const {d} of layers) if (!DMAP.has(d)) throw Error('Неизвестная наклейка: '+d);
    const id = String(i).padStart(2,'0');
    const texture = (prefix,image)=>{
      const key = prefix+id;
      writeFileSync(join(textures,key+'.png'),image.toBuffer('image/png'));
      return key;
    };
    // Такой же порядок у ракурсов мастерской и у параметров M_Paint.
    const zones=new Set(layers.flatMap(q=>!q.z || q.z==='S'?['L','R']:[q.z]));
    const panels=i ? ['R','B','L','F','T'].reduce((mask,z,j)=>mask | (zones.has(z)?1<<j:0),0) : 31;
    return {
      panels,
      name, brand:i?'Харовск':'ТАЗ', price:0,
      description:descriptions[name] || 'Готовый рисунок для кузова «Сарая».',
      view:{...wrapViews[wrapView(layers)],duration:.80},
      atlas:texture('t_wrap_',atlas), thumb:texture('t_wrapcard_',preview)
    };
  });
  return { id:'wrap',name:'Винил',options };
}

if (process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)) {
  if (!process.argv[2]) throw Error('Укажи каталог выгрузки');
  const dir = resolve(process.argv[2]);
  const slot = await writeWraps(dir);
  writeFileSync(join(dir,'slot.json'),JSON.stringify(slot,null,2));
  console.log('Винил:',slot.options.length,'вариантов в',dir);
}
