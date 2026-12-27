// Каталог Windows использует те же названия, описания и планы, что и карточки браузерной мастерской.
import { descriptions, anchors } from '../../js/showroom.js';
import { rimBrand } from '../../js/rimcatalog.js';
import { tyreBrand } from '../../js/tyrecatalog.js';
import { partBrand } from '../../js/partbrand.js';
import { catalogView, wheelViews } from './views.mjs';

const colors = [
  ['Заводская','dcdad3'],['Рубин','9c1530'],['Пламя','ce3617'],['Янтарь','e19027'],
  ['Лимон','ebcf4b'],['Амулет','125643'],['Лагуна','117b83'],['Океан','18447e'],
  ['Космос','192132'],['Баклажан','562641'],['Графит','37393e'],['Кварц','7e898f'],
  ['Снежная королева','c1c9d0'],['Белое облако','f5f4f2'],['Чёрная ночь','111318']
];
// Покрытие дисков задано отдельно от эмали кузова. Нулевой цвет берётся из материала детали.
const rimColors = [
  ['Заводской','c5c5c5'],['Полированное серебро','eff3f6'],['Графит','555a61'],['Антрацит','202329'],
  ['Шампань','d7ba89'],['Тёмная бронза','916139'],['Янтарь','ebb84e'],['Медь','bc6944'],
  ['Киноварь','ce281d'],['Пурпур','912252'],['Индиго','4f4397'],['Кобальт','254d95'],
  ['Бирюза','168c99'],['Мята','4daf94'],['Зелёное яблоко','a0cf47']
];
const finishes = [
  ['Заводской',null,'Вернуть исходное покрытие, сохранив выбранный цвет.'],
  ['Металлик',[.29,.69,1,.065,.75],'Светлые частицы под прозрачным лаком проявляются при повороте машины к свету.'],
  ['Глянец',[.32,.10,1,.055,.08],'Гладкая эмаль под лаком. На изгибах крыльев хорошо видны отражения ламп.'],
  ['Матовый',[.74,.08,.10,.48,.03],'Покрытие рассеивает блики. Грани кузова остаются заметными в мягком свете.']
];
const wide = {yaw:-.56,pitch:.172,dist:6.85,t:[0,.70,.1],duration:.82};
// Видимый борт при Y>0 в UE. Точки выпусков и вынесенных зеркал меняются с деталью.
export function bodyPoint(id,i) {
  let [x,y,z]=anchors[id];
  // В браузере над крышей и под бампером оставлено место для подписей.
  // В UE подпись появляется рядом с точкой, сам кружок лежит на детали.
  if (id==='kit') y=1.47;
  if (id==='splitter') {
    y=.173;
    z=[2.136,2.194,2.249,2.259,2.270][i]??2.136;
  }
  if (id==='mirror' && i===3) [x,y,z]=[.826,1.06,1.37];
  if (id==='exhaust' && i===2) x=.064;
  if (id==='exhaust' && i===4) [x,y,z]=[.95,.135,-.633];
  return [100*z,100*x,100*y];
}
export function prepareCatalog(custom) {
  for (const slot of custom.slots) {
    const id=slot.id, desc=descriptions[id];
    for (const [i,opt] of slot.options.entries()) {
      opt.view=catalogView(id,i,slot.view);
      if (anchors[id]) opt.pin=bodyPoint(id,i);
      opt.brand=id==='rims'?rimBrand(i):id==='tyre'?tyreBrand(i):partBrand(id,i)?.name||(!i?'ТАЗ':'Харовск');
      opt.description=(Array.isArray(desc)?desc[i]:desc)||'Деталь для ТАЗ «Сарай». Проверь посадку на машине перед установкой.';
      if(id==='rims')opt.description='Выбери обе оси или одну пару колёс. Рисунок, размер и два цвета диска настраиваются отдельно.';
      if(id==='tyre')opt.description=opt.description.split(' Комплект на обе оси.')[0].split(' Нижнюю можно')[0];
      if(id==='spoiler')opt.description='Крепится к крышке багажника. Поверни камеру, чтобы оценить высоту и вылет над задним стеклом.';
      if(id==='caliper')opt.description='Суппорты видны сквозь спицы диска. Сравни их с установленным комплектом.';
    }
  }
  const kits=[{name:'Заводская сборка',price:0,parts:{}},...custom.kits];
  const pack={id:'kit',name:'Комплекты обвеса',options:kits.map((o,i)=>({
    ...o,brand:i?'Посадка 35':'ТАЗ',view:wide,pin:bodyPoint('kit',i),
    description:i?'Комплект кузовных деталей. Эмаль и винил сохранятся. После установки можно менять детали по одной.':
      'Снять изменения кузова и колёс. Эмаль и винил сохранятся.'
  }))};
  const paint={id:'color',name:'Цвет кузова',options:colors.map(([name,color],i)=>({
    name,color,price:0,view:wide,brand:'Малярная',
    description:i?'Новая эмаль для кузова и окрашенных элементов обвеса. Хром, стёкла, оптика и пластик сохранят свой цвет.':
      'Исходный цвет «Сарая». Покрытие можно выбрать отдельно.'
  }))};
  const coat={id:'finish',name:'Покрытие',options:finishes.map(([name,finish,description])=>({
    name,finish,description,price:0,view:wide,brand:'Малярная'
  }))};
  custom.menu=[pack,paint,coat];
  const channel=(id,name,description)=>({
    id,name,options:rimColors.map(([n,color],i)=>({
      name:n,brand:'Малярная',price:0,color:!i && id==='rimLip'?'dadada':color,
      description:i?description:'Вернуть исходный цвет этой части диска. Другие настройки сохранятся.'
    }))
  });
  custom.wheelMenu=[
    channel('rimFace','Основной цвет','Цвет лицевой части и спиц. Вторую зону можно окрасить отдельно.'),
    channel('rimLip','Второй цвет','Окраска обода или крышки ступицы зависит от конструкции диска.'),
    {id:'rimSize',name:'Размер диска',options:custom.sizes.map(({name,mm})=>({
      name,brand:name,price:0,description:'Диаметр тормозного диска '+mm+' мм. Высота профиля шины подобрана под размер обода. Наружный диаметр колеса сохранён.'
    }))}
  ];
  for (const slot of [...custom.slots,...custom.wheelMenu]) {
    if (!['rims','tyre','caliper','disc','rimFace','rimLip','rimSize'].includes(slot.id)) continue;
    slot.axles=wheelViews(slot.id);
    for (const opt of slot.options) opt.view=slot.axles[0];
  }
}

// Собираем оригинальные векторные клейма в одну текстуру для HUD. По 512×224, 4×8 ячеек.
export async function brands(custom, root) {
  const {createCanvas,loadImage}=await import('@napi-rs/canvas');
  const {writeFileSync}=await import('node:fs');
  const canvas=createCanvas(2048,1792), ctx=canvas.getContext('2d'), cache=new Map();
  for (const {id,options} of [...custom.menu,...custom.slots]) for(const [i,o] of options.entries()) {
    if (id==='sound' && i>0 && i<=4) {
      const img=await loadImage('tex/stereo'+i+'.webp'), scale=Math.min(498/img.width,208/img.height);
      const w=img.width*scale,h=img.height*scale;
      o.logo=cache.size;
      ctx.drawImage(img,o.logo%4*512+(512-w)/2,Math.floor(o.logo/4)*224+(224-h)/2,w,h);
      cache.set('stereo'+i,o.logo);
      continue;
    }
    const mark=partBrand(id,i);
    if (!mark) continue;
    if(!cache.has(mark.svg)) {
      const index=cache.size;
      if(index>=32)throw Error('Атлас клейм заполнен');
      const svg=mark.svg.replaceAll('currentColor','#ffffff').replace('width="78%" height="64%"','width="500" height="210"');
      ctx.drawImage(await loadImage(Buffer.from(svg)),index%4*512+6,Math.floor(index/4)*224+7);
      cache.set(mark.svg,index);
    }
    o.logo=cache.get(mark.svg);
    o.brand=mark.name;
  }
  const emblems=new Map();
  for (const {id,options} of custom.slots) {
    if (id==='tyre' || id==='sound') continue;
    for(const o of options)if(o.logo!=null)emblems.set(o.brand.toUpperCase(),o.logo);
  }
  for (const o of custom.slots.find(s=>s.id==='rims').options)
    o.logo??=emblems.get(o.brand.toUpperCase());
  writeFileSync(root+'/textures/t_brands.png',canvas.toBuffer('image/png'));
}
