// Оригинальные печатные материалы и ковёр для нативного бокса.
// После восстановления PosadkaData и npm ci --prefix tools/unreal
// node tools/unreal/bay_prints.mjs <папка кадров Blender с *_front.png> [вывод]
// Развёртки стен и листов соответствуют секциям 35 и 33 гаража P35M.
import {createCanvas,loadImage} from '@napi-rs/canvas';
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
const root=fileURLToPath(new URL('../../',import.meta.url));
const [renders,out=join(root,'unreal/Content/Python/Workshop')]=process.argv.slice(2);
mkdirSync(out,{recursive:true});
let seed=2809499903; // Исходное состояние перед рисованием вывесок.
const rand=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
const pi=Math.PI, tau=2*pi;
let canvas,g;
function init(h) {
  canvas=createCanvas(2048,2*h);g=canvas.getContext('2d');g.scale(2,2);
  g.lineJoin='round';g.lineCap='round';rect(0,0,1024,h,'#272725');
}
function rect(x,y,w,h,c){g.fillStyle=c;g.fillRect(x,y,w,h);}
function text(s,x,y,size,c,max,align='center',weight=600,font='DejaVu Sans'){
  g.fillStyle=c;g.textAlign=align;g.textBaseline='middle';g.font=weight+' '+size+'px "'+font+'"';g.fillText(s,x,y,max);
}
function line(p,c,width,close=false) {
  g.beginPath();for(const [x,y] of p)g.lineTo(x,y);
  if(close){g.closePath();g.fillStyle=c;g.fill();}
  else {g.lineWidth=width;g.strokeStyle=c;g.stroke();}
}
function oval(x,y,r,h,c,a=0){
  g.fillStyle=c;g.beginPath();g.ellipse(x,y,r,h,a,0,tau);g.fill();
}
function pin(x,y,r){
  oval(x+.8,y+1.1,r+1,r+.7,'#24190daa');oval(x,y,r,r,'#342f28');
  oval(x-.24,y-.35,r*.81,r*.85,'#92928a');oval(x-.8,y-1,r*.48,r*.43,'#e1d9b8');
  line([[x-r*.66,y+r*.45],[x+r*.66,y-r*.45]],'#27241e',.82);
}
function kharovsk(){
  // Берём именно геометрию UE после правки кварталов и все ориентиры
  // из пакета игры. Координаты OSM — метры на восток и юг.
  const data=name=>JSON.parse(readFileSync(join(root,'unreal/Content/PosadkaData',name)));
  const d=data('osm.json'),{poi}=data('runtime/world.json');
  const project=(id)=>{
    const {position:[x,y]}=poi.find(p=>p.id===id);
    return [249-y*.00115,158+x*.00115];
  };
  const paper='#efe4c2',ink='#274344',red='#9d3927';
  rect(0,0,512,332,'#cdb791');rect(5,5,502,322,ink);rect(6,6,500,320,paper);
  g.save();g.beginPath();g.rect(11,10,490,297);g.clip();
  g.translate(249,158);g.scale(.115,.115);
  for(const p of d.forest){
    line(p,'#b4bf8c',0,true);
    g.save();g.clip();
    for(let i=0;i<95;i++)for(let j=0;j<60;j++){
      const x=45*i-2100+22*(j%2),y=45*j-1300;
      line([[x,y+7],[x,y-12],[x-6,y-6],[x+6,y-6],[x,y-12]],'#74936b99',3);
    }
    g.restore();
  }
  // Кубена экспортирована замкнутым контуром обоих берегов.
  line(d.river,'#64949f',6);
  line(d.river,'#97bcb9',0,true);
  line(d.stream,'#6396a4',20);line(d.stream,'#a3cbca',12);
  line(d.foot,ink,9);
  for(const [,,w,p] of d.L)line(p,'#b49073',w+1.8);
  for(const [x,y,w,h,a] of d.B){
    g.save();g.translate(x,y);g.rotate(-a);
    rect(-w/2,-h/2,w,h,w*h>340?'#805e4a':'#ad8967');g.restore();
  }
  for(const border of [true,false])for(const [a,b,p,k] of d.E){
    const w=k==='M'?24:12;
    line([d.N[a],...p,d.N[b]],border?'#965840':k==='M'?'#dfa965':'#fff8dc',w+(border?7:0));
  }
  line(d.rail,'#2e3933',17);g.setLineDash([33,19]);line(d.rail,'#fffce8',9);g.setLineDash([]);
  for(let i=-4;i<=4;i++)line([[i*500,-1400],[i*500,1400]],'#657d7855',2.8);
  for(let i=-2;i<=2;i++)line([[-2200,i*500],[2200,i*500]],'#657d7855',2.8);
  g.restore();

  // Ручная вёрстка по направлениям улиц. Светлая обводка отделяет мелкий
  // шрифт от домов даже после сжатия текстуры.
  function label(s,x,y,a,w,size=6.7,color='#3b312a'){
    g.save();g.translate(x,y);g.rotate(a);
    g.textAlign='center';g.textBaseline='middle';
    g.font='600 '+size+'px "DejaVu Sans"';g.lineWidth=1.8;g.strokeStyle=paper;
    g.strokeText(s,0,0,w);text(s,0,0,size,color,w);g.restore();
  }
  label('р. Кубена',282,24,.16,42,7.6,'#28586d');
  label('Пустораменская',97,105,.23,64);
  label('ул. Седовцев',158,79,1.12,49);
  label('Архангельская',176,245,-1.25,60);
  label('ул. Ленина',220,268,-1.42,51);
  label('Ленинградская',281,69,-1.27,57);
  label('ул. Свободы',336,110,.06,52);
  label('Советская',256,161,.13,44);
  label('ул. Прокатова',300,186,-.06,56);
  label('ул. Энергетиков',366,160,.031,63);
  label('ул. Чкалова',291,215,-.03,47);
  label('Полевая',365,240,0,35);
  label('Молодёжная',407,71,1.46,53);
  label('Промышленная',421,208,-1.5,53);
  for(const [id,s,dx,dy] of [['вокзал','ст. Харовская',-50,0],['црб','ЦРБ',13,3],['дк','ДК',0,-11]]){
    const [x,y]=project(id);
    rect(x-3,y-3,6,6,paper);rect(x-2.2,y-2.2,4.4,4.4,ink);
    label(s,x+dx,y+dy,0,73,7.4,ink);
  }
  rect(14,14,128,38,ink);rect(16,16,124,34,paper);rect(17,17,122,32,ink);
  text('ХАРОВСК',78,29,18,'#ffeac4',115,'center',800,'DejaVu Serif');
  text('ВОЛОГОДСКАЯ ОБЛАСТЬ',78,43,6.7,'#ebd7b1',113);
  text('С',475,23,9,ink,16);
  line([[475,30],[468,54],[475,49],[482,54]],ink,0,true);
  line([[475,34],[475,48],[480,51]],paper,0,true);
  line([[11,307],[501,307]],ink,.6);
  text('© Участники OpenStreetMap   ·   ODbL',489,317,7,ink,202,'right');
  text('0                  500 м',22,313,6,ink,72,'left');
  for(let k=0;k<5;++k)rect(23+k*11.5,318,11.5,2.1,k%2?'#ac956d':ink);

  // Карандашом отмечены два места из runtime/world.json, где покупают
  // запчасти и работают с машиной. У бумажной карты нет условных меток HUD.
  for (const id of ['запчасти','гараж']){
    const [x,y]=project(id),dots=[];
    for(let i=0;i<38;i++){
      const a=.74+tau*i/32;
      dots.push([x+(.18*Math.sin(3*a)+1)*9*Math.cos(a)-i*.03,y+7*Math.sin(a)+.51*Math.sin(2*a)]);
    }
    line(dots,'#a32b1eda',1.25);oval(x,y,1.7,1.7,red);
  }
  const [x,y]=project('гараж');
  line([[x+8,y-5],[448,142],[486,140]],red,1.2);
  g.save();g.translate(466,134);g.rotate(-.083);g.transform(1,0,-.22,1,0,0);
  text('БОКС 35',0,0,9,red,39);g.restore();
  // Угол удерживают две пожелтевшие полоски ленты.
  for(const [px,py,a,w] of [[12,237,-.06,47],[489,292,.82,42]]){
    g.save();g.translate(px,py);g.rotate(a);
    rect(-7,-w/2,14,w,'#ab824245');rect(-6,-w/2,1.1,w,'#fff3ab85');
    line([[-7,w/2],[-4,w/2-1],[1,w/2],[7,w/2-.5]],'#65442a66',.56);
    g.restore();
  }
  for(const x of [12,500])for(const y of [11,321])pin(x,y,2.3);
}
function rug(){
  g.save();g.translate(0,344);
  const navy='#19202b',wine='#71222a',madder='#933b34',cream='#d8b582',copper='#b17442',blue='#4b6b6a',coal='#281d22';
  const petal=(x,y,s,n,c,f,a=0)=>{
    g.save();g.translate(x,y);g.rotate(a);
    for(let i=0;i<n;++i){g.rotate(tau/n);oval(s*.54,0,s*.45,s*1.31/n,c);oval(s*.57,0,s*.21,s*.54/n,f);}
    oval(0,0,s*.29,s*.29,coal);oval(0,0,s*.18,s*.18,c);g.restore();
  };
  for(const [i,c] of [[0,coal],[3,cream],[5,wine],[10,copper],[12,navy],[33,cream],[35,wine],[40,coal],[41,cream],[43,wine]])
    rect(i,i,512-2*i,324-2*i,c);
  for(let h=0;h<4;++h){
    g.save();g.translate([0,512,512,0][h],[0,0,324,324][h]);g.rotate(pi*.5*h);
    const w=h%2?324:512;
    for(const y of [7.4,37.4])for(let x=7;x<w-5;x+=5)oval(x,y,1.8,1.2,cream);
    for(let p=10;p<w-24;p+=22){
      const q=p+11;
      line([[p,22],[q,16],[p+22,22],[q,29],[p,22]],copper,1);
      petal(q,22,10,8,madder,cream);petal(q,22,5,5,cream,wine);
      oval(p+1,25,3,1.35,blue,.65);oval(p+1,19,3,1.35,cream,-.65);
    }
    g.restore();
  }
  g.save();g.beginPath();g.rect(44,44,424,236);g.clip();
  for(let i=-1;i<=19;++i)for(let j=0;j<=9;++j){
    const x=45+i*23+11.5*(j%2),y=51+25*j;
    line([[x-12,y+12],[x,y-8],[x+12,y+12]],'#c38756',.63);
    petal(x,y+7,7,(i+j)%2?8:6,(i+j)%2?copper:navy,cream);
    for(const d of [-1,1])oval(x+d*7,y,3.5,1.5,blue,d*.83);
  }
  function medallion(x,y,r){
    g.save();g.translate(x,y);g.scale(r,r);
    for(const [k,c] of [[1,coal],[.976,cream],[.94,navy],[.79,copper],[.77,cream],[.75,madder],[.65,coal],[.62,blue],[.47,cream],[.44,navy]]){
      const p=[];
      for(let j=0;j<240;++j){
        const a=tau*j/240,R=k*(.89+.055*Math.cos(12*a)+.038*Math.cos(24*a)+.032*Math.cos(6*a));
        p.push([1.18*R*Math.cos(a),R*Math.sin(a)]);
      }
      line(p,c,0,true);
    }
    g.scale(1.18,1);
    for(let j=0;j<24;++j){
      g.rotate(tau/24);
      petal(.746,0,.08,7,cream,madder);
      if(j%2)petal(.46,0,.108,6,copper,navy);
    }
    petal(0,0,.39,12,copper,cream);petal(0,0,.27,8,wine,navy);
    petal(0,0,.135,7,cream,copper);
    g.restore();
  }
  for(const x of [44,468])for(const y of [44,280])medallion(x,y,62);
  for(const x of [110,402])medallion(x,162,55);
  medallion(256,162,105);
  g.restore();g.restore();
}
function plate(x,y,w,h,base,ink,label) {
  g.save();g.translate(x,y);
  rect(0,0,w,h,base);
  g.lineWidth=h*.019;g.strokeStyle=ink;g.beginPath();g.roundRect(h*.063,h*.065,w-h*.126,h*.87,h*.08);g.stroke();
  text(label,w/2,h*.508,h*.65,ink,w-h*.73);
  for(const a of [.19*h,w-.19*h]){
    for(let k=1;k<.35*h;k+=.58)rect(a-2,h*.5+k,5*rand(),1,'#4d1b0e35');
    pin(a,h*.5,h*.044);
  }
  for(let i=0;i<w*1.9;++i){
    const p=rand()*w,q=rand()**4*.17*h;
    oval(p,i%2?q:h-q,rand()**4*2.9+.2,rand()*.96+.16,rand()>.55?'#472415a4':'#ad764984');
  }
  g.restore();
}
function wallClock() {
  g.save();g.translate(644,109);
  for(const [r,c] of [[108,'#170f0c'],[106,'#553523'],[103,'#835535'],[100,'#2e1e16'],[96,'#b59d72'],[94,'#221c17'],[91,'#eee3c8']])oval(0,0,r,r,c);
  for(let j=0;j<60;++j){
    g.save();g.rotate(j*tau/60);rect(-.7,78+(j%5?6:0),j%5?1:2, j%5?4:10,'#271d16');g.restore();
    if(!(j%5)) text(String(j/5||12),64*Math.sin(j*tau/60),-64*Math.cos(j*tau/60),19,'#352d22',28);
  }
  text('ЯНТАРЬ',0,-32,7,'#42392c',46);text('СДЕЛАНО В СССР',0,39,4,'#655848',48);
  for(const [r,a,w,c] of [[52,-.93,4,'#241f1c'],[80,1.45,3,'#322c22'],[78,3.3,1,'#a42416']]){
    g.save();g.rotate(a);rect(-w/2,-r,w,r+14,c);g.restore();
  }
  oval(0,0,5,5,'#5c2218');oval(-18,-41,68,18,'#ffffff2f',-.34);g.restore();
}
async function posters(){
  const jobs=[['saray','САРАЙ','01','ЗАДНИЙ ПРИВОД','92 Л. С.'],['torp','ТОРПЕДА','04','ПЕРЕДНИЙ ПРИВОД','89 Л. С.'],['partner','ПАРТНЁР','05','ПЕРЕДНИЙ ПРИВОД','98 Л. С.']];
  for (const [i,[id,name,n,drive,power]] of jobs.entries()){
    const pic=await loadImage(join(renders,id+'_front.png'));
    const accent=['#bf722d','#9a3325','#174358'][i];
    g.save();g.translate(i*256,0);
    rect(0,0,256,512,'#ded7bd');
    rect(7,8,242,51,accent);
    text('ЗА  РУЛЁМ',18,34,28,'#f5ecd2',171,'left',800);
    text('№ '+n,237,33,14,'#fff4d9',50,'right');
    text('ХАРОВСК     •     МЕСТНЫЙ АВТОКЛУБ',128,78,9,'#44342a',229);
    text('ТАЗ',17,118,22,accent,75,'left');
    text(name,238,117,24,'#292929',164,'right');
    rect(16,138,224,1,'#362d20');
    // Полоса фотографии — рендер собственных 15 панелей, без сторонних логотипов.
    g.drawImage(pic,10,151,236,133);
    rect(10,284,236,10,accent);
    text(drive,16,312,9,'#302e2c',136,'left');
    text(power,239,312,10,accent,62,'right');
    const notes=[['Как сберечь кузов','после зимы'],['На подъёмнике','пятидверный хетчбэк'],['Седан на дорогах','Русского Севера']][i];
    for(const [k,s] of notes.entries())text(s,16,353+22*k,18,'#29292a',220,'left',700,'DejaVu Serif');
    rect(16,405,224,1,'#5c5650');
    text('ВЫБОР ШИН    /    КУЗОВНОЙ РЕМОНТ',16,426,8.2,'#41362a',222,'left');
    text('ВОЛОГОДСКАЯ ОБЛАСТЬ',16,471,7,'#292522',130,'left');
    for(let k=0;k<38;++k)rect(165+k*1.85,460,.35+rand(),23,'#292521');
    for(const a of [12,244])pin(a,13,2.6);
    g.restore();
  }
  g.save();g.translate(768,0);
  rect(0,0,256,512,'#e5deca');rect(0,0,256,51,'#831e16');
  text('ХАРОВСК',12,26,18,'#fbebcd',134,'left');
  text('2015',234,26,25,'#fbebcd',95,'right');
  for(let i=0;i<12;++i){
    g.save();g.translate(9+i%2*121,56+Math.floor(i/2)*75);
    const month=new Date(Date.UTC(2015,i,1));
    const offset=(month.getUTCDay()+6)%7;
    text(month.toLocaleString('ru',{month:'long',timeZone:'UTC'}).toUpperCase(),57,6,8.5,'#8b291b',110);
    for (let j=0;j<7;++j)text(['ПН','ВТ','СР','ЧТ','ПТ','СБ','ВС'][j],10+j*16,16,6.7,j>4?'#962a1d':'#2d2823',16);
    for(let k=0;k<new Date(Date.UTC(2015,i+1,0)).getUTCDate();k++){
      const j=(k+offset)%7;
      text(String(k+1),10+j*16,25+Math.floor((k+offset)/7)*8.4,7.45,j>4?'#962a1d':'#25201a',14);
    }
    g.restore();
  }
  pin(127,7,3.1);g.restore();
}
// Волокна, блики на сгибах бумаги, сколы и подтёки. Значения высоты
// превращаются в касательные нормали, чтобы свет менялся вместе с углом.
function finish(wall){
  const w=canvas.width,h=canvas.height,im=g.getImageData(0,0,w,h),d=im.data;
  const heights=new Float32Array(w*h);
  const fabric=wall&&g.getImageData(0,688,1024,648).data;
  const table=new Float32Array(256*256);
  for(let i=0;i<table.length;++i)table[i]=rand()-.5;
  const noise=(x,y)=>{
    const u=Math.floor(x),v=Math.floor(y),a=x-u,b=y-v;
    const q=(i,j)=>table[(i&255)+((j&255)<<8)];
    return (q(u,v)*(1-a)+q(u+1,v)*a)*(1-b)+(q(u,v+1)*(1-a)+q(u+1,v+1)*a)*b;
  };
  for(let j=0;j<h;++j)for(let i=0;i<w;++i){
    const x=i/2,y=j/2,t=i+w*j,k=t*4,b=rand()-.5;
    const stain=noise(x/26,y/23),dust=noise(x/7,y/6.75);
    let tone=1+stain*.089+dust*.056+b*.068,height=dust*.09+b*.093;
    if(wall&&y>=862){
      const q=(y-862)/162,wear=noise(x/4,y/3)*.4+noise(x/23,y/18)*.39+.25*b+.27*q*q+stain*.35;
      const exposed=wear>.456,deep=wear>.57;
      const c=deep?[89,69,48]:exposed?[155,145,122]:[57,83,77];
      for(let m=0;m<3;++m)d[k+m]=c[m];
      tone+=.21*stain+.24*dust+.22*b+noise(x/3,y/69)*.26-.45*q**4;
      height+=.38*wear-(exposed?.52:0)-(deep?.32:0);
    } else if(wall&&x<512&&y>=344&&y<668){
      // На 3,28 метра приходится 1016 текселей. Выборка узора по узлам
      // основы с небольшим сдвигом по утку убирает гладкую печатную кромку.
      const s=(y-344)/324;
      const drape=x/79+noise(x/72,s*2)*.21+.1*s;
      const fold=Math.sin(tau*drape),edge=Math.min(x,512-x,y-344,668-y);
      const knot=noise(i/2.4,j/3.1);
      const a=Math.round(i+3.5*noise(x/62,s*3)+.7*fold+.98*b);
      const v=Math.round(j+2.8*noise(x/71,s*4)+1.1*noise(x/13,y/47)+1.35*knot);
      const source=(Math.min(1023,Math.max(0,a))+1024*Math.min(647,Math.max(0,v-688)))*4;
      const warp=Math.cos(tau*i/3.1+.9*noise(x/12,y/7));
      const weft=Math.sin(tau*j/4.2+.9*noise(x/21,y/2));
      const pile=.28*warp+.33*weft+.28*warp*weft+.61*knot;
      const worn=Math.max(0,.7-edge*.055)+Math.max(0,stain*.38+dust*.27+s*s*.22);
      for(let m=0;m<3;++m){
        const dye=fabric[source+m];
        d[k+m]=dye+(.09+worn*.51)*([166,135,108][m]-dye);
      }
      height+=.16*b+.29*pile+.17*d[k]/170+2.2*fold+1.1*noise(x/9,y/92);
      tone+=.21*pile+.14*b+.14*noise(x/17,y/113)-.14*s*s-.12*Math.max(0,1-edge/9);
    } else if(wall&&x<512&&y<332){
      const edge=Math.min(x,512-x,y,332-y);
      const fold=Math.min(Math.abs(x-128+.55*noise(y/17,3)),Math.abs(x-256-y*.006),
                          Math.abs(x-384+y*.005),Math.abs(y-163-x*.008));
      const crease=Math.exp(-fold*.94);
      // Ломаные линии старых сгибов и намокший правый нижний угол.
      const tide=Math.hypot(512-x,(332-y)*1.3)+6*stain+3*dust-68;
      const age=.41*Math.exp(-edge/12)+.16*Math.exp(-Math.abs(tide))+(tide<0?.12:0);
      d[k]-=19*age;d[k+1]-=68*age;d[k+2]-=107*age;
      tone+=crease*.17-Math.exp(-Math.abs(fold-1.55)*.97)*.105+.042*noise(x/1.4,y/.6);
      height+=crease*(.6+.28*dust)+noise(x/23,y/38)*.61+noise(x/6,y/14)*.24;
    } else if(!wall){
      const fold=Math.abs(y-255);
      tone+=Math.exp(-fold*.56)*.24-Math.exp(-Math.abs(fold-1.5)*.69)*.18;
      height+=.9*Math.exp(-fold*.59)+noise(x/23,y/38)*.3;
      tone-=.11*(1-Math.min(1,Math.min(x%256,256-x%256,y,512-y)/11));
    } else {
      height+=.31*(d[k+1]/255)+.06*noise(x/1.8,y/1.6);
      tone+=noise(x/4,y/89)*.09;
    }
    heights[t]=height;
    for(let ch=0;ch<3;++ch)d[k+ch]=d[k+ch]*tone+2.6*b;
  }
  g.putImageData(im,0,0);
  writeFileSync(join(out,wall?'g_wall.png':'g_poster.png'),canvas.toBuffer('image/png'));
  if(!wall)return;
  for(let i=0;i<heights.length;++i){
    // Не переносить градиент в конец предыдущей строки атласа.
    const col=i%w;
    const x=heights[col?i-1:i]-heights[col<w-1?i+1:i];
    const y=heights[i+w<heights.length?i+w:i]-heights[i>=w?i-w:i];
    const r=127/Math.hypot(x,y,1);
    d.set([128+r*x,128+r*y,128+r,255],4*i);
  }
  g.putImageData(im,0,0);writeFileSync(join(out,'g_wall_n.png'),canvas.toBuffer('image/png'));
}
init(1024);kharovsk();rug();wallClock();
plate(0,688,752,162,'#d6d3bf','#171d1e','ХАРОВСК');
plate(528,228,492,124,'#23424d','#e4d5b4','БОКС № 35');
plate(528,373,281,90,'#21543f','#e6e5d2','ВЫХОД');
plate(528,482,478,95,'#852f20','#ebdbc2','НЕ КУРИТЬ');
plate(528,595,470,76,'#283e55','#e3dcc2','ШИНОМОНТАЖ');
finish(true);
if(renders){init(512);await posters();finish(false);}
