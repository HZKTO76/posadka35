// Оригинальные печатные материалы и ковёр для нативного бокса.
// node tools/unreal/bay_prints.mjs <папка кадров Blender с *_front.png> [вывод]
// Развёртки стен и листов соответствуют секциям 35 и 33 гаража P35M.
import {createCanvas,loadImage} from '@napi-rs/canvas';
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
const root=fileURLToPath(new URL('../../',import.meta.url));
const [renders,out=join(root,'unreal/Content/Python/Workshop')]=process.argv.slice(2);
mkdirSync(out,{recursive:true});
let seed=351989;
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
  // Выгрузка OSM проекта. Масштаб исходной съёмки в метрах.
  const d=JSON.parse(readFileSync(join(root,'tools/osm/data/city.json')));
  rect(0,0,512,332,'#cec2a9');rect(5,5,502,322,'#403b30');rect(6,6,500,320,'#f2e5c0');
  g.save();g.beginPath();g.rect(10,10,492,300);g.clip();
  g.translate(249,158);g.scale(.115,.115);
  for(const p of d.forest)line(p,'#a3ac78',0,true);
  for(const x of [-2100,-1400,-700,0,700,1400,2100])line([[x,-1600],[x,1600]],'#85765765',3);
  for(const z of [-1400,-700,0,700,1400])line([[-2200,z],[2200,z]],'#85765765',3);
  for(const [p,w] of [[d.river,59],[d.stream,14]]){line(p,'#487884',w+7);line(p,'#80b6bc',w);}
  for(const [x,y,w,h,a] of d.B){
    g.save();g.translate(x,y);g.rotate(a);rect(-w/2,-h/2,w+2,h+2,'#967154');g.restore();
  }
  for(const border of [true,false])for(const [a,b,p,k] of d.E){
    const w=k==='M'?26:14;
    line([d.N[a],...p,d.N[b]],border?'#96634a':k==='M'?'#ddb170':'#fff8dc',w+(border?7:0));
  }
  line(d.rail,'#252321',15);g.setLineDash([33,19]);line(d.rail,'#fffce8',8);g.setLineDash([]);
  const used=new Set(),placed=[];
  for(const [a,b,p,,s] of d.E) {
    if(!s || used.has(s))continue;
    const [x,y]=d.N[a],[u,v]=d.N[b],cx=(x+u)/2,cy=(y+v)/2;
    if(Math.hypot(x-u,y-v)<370||placed.some(([i,j])=>Math.abs(cx-i)<530&&Math.abs(cy-j)<110))continue;
    placed.push([cx,cy]);used.add(s);
    g.save();g.translate(cx,cy);g.rotate(Math.atan((v-y)/(u-x)));
    text(s,0,-44,43,'#322d24',Math.min(700,Math.hypot(x-u,y-v)), 'center',500);
    g.restore();
  }
  g.restore();
  rect(10,10,139,38,'#233835');
  text('ХАРОВСК',79,24,16,'#ffeac4',120);
  text('ВОЛОГОДСКАЯ ОБЛАСТЬ',79,39,6.5,'#ebd7b1',120);
  text('© Участники OpenStreetMap   ·   ODbL',494,318,6.2,'#252724',203,'right');
  text('0                  500 м',13,317,6,'#211f19',72,'left');
  for(let k=0;k<5;++k)rect(13+k*11.5,322,11.5,1.8,k%2?'#a49072':'#3b3026');
  for(const x of [31,120,410])for(let i=0;i<3;++i){
    const u=x+rand()*39,v=92+rand()*90;oval(u,v,2,2,'#801916');line([[u-7,v+6],[u+6,v-6]],'#813621',.66);
  }
  for (const x of [12,500])for(const y of [11,321])pin(x,y,2.3);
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
      const weave=Math.sin(2.12*j+noise(i/8,j/7)*1.8)*.68+Math.cos(i*2.96+.41*j)*.28;
      const pile=(b+.31*weave),fold=noise(x/46,y/158);
      const edge=Math.min(x,512-x,y-344,668-y);
      const worn=Math.max(0,.7-edge*.047)+Math.max(0,stain*.56+dust*.24);
      height+=.36*pile+.17*weave+.46*fold+.15*d[k]/170;
      tone+=.36*pile+.3*fold-.14*Math.max(0,1-edge/8);
      for(let m=0;m<3;++m)d[k+m]+=worn*(112-d[k+m])*.46;
    } else if(!wall||(x<512&&y<332)){
      const fold=wall?Math.min(Math.abs(x-128),Math.abs(x-256),Math.abs(x-384),Math.abs(y-163)):Math.abs(y-255);
      tone+=Math.exp(-fold*.56)*.24-Math.exp(-Math.abs(fold-1.5)*.69)*.18;
      height+=.9*Math.exp(-fold*.59)+noise(x/23,y/38)*.3;
      if(!wall) tone-=.11*(1-Math.min(1,Math.min(x%256,256-x%256,y,512-y)/11));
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
    const x=(heights[i-1]||0)-(heights[i+1]||0),y=(heights[i+w]||0)-(heights[i-w]||0);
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
