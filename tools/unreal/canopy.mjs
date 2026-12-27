// Летняя берёзовая ветка для августовского солнца Харовска. Та же развёртка
// карточек, что у зимних веток в js/world.js, развилка по центру нижнего края.
import { createCanvas } from '@napi-rs/canvas';
import { RNG } from '../../js/util.js';

export function canopy(){
  const size=1024,image=createCanvas(size,size),g=image.getContext('2d'),r=RNG(350815);
  g.lineCap='round';
  g.translate(38,0);g.scale(948/1024,1);
  function stroke(a,b,width,ink){
    g.lineWidth=width;
    g.strokeStyle=ink;
    g.beginPath();g.moveTo(...a);g.lineTo(...b);g.stroke();
  }
  function leaf([x,y],angle,light){
    const length=r.r(17,31),wide=length*r.r(.12,.39);
    const k=light*r.r(.67,1.35), yellow=r()<.052, bend=r.r(-.24,.24)*length;
    const color=f=>'rgb('+[yellow?159:94,yellow?146:126,yellow?52:56].map(v=>Math.round(v*k*f)).join(',')+')';
    g.save();g.translate(x,y);g.rotate(angle);
    // Черешок и две половинки зубчатой пластинки, согнутые вдоль жилки.
    stroke([0,1],[0,-5],1.05,'#646333');
    for(const side of [-1,1]){
      g.beginPath();g.moveTo(0,-3);
      for(let i=1;i<14;i++){
        const t=i/14,w=Math.sin(Math.pow(t,.66)*Math.PI);
        g.lineTo(bend*t*t+side*wide*w*(i%2?.91:1.08),-3-t*length);
      }
      g.lineTo(bend,-3-length);g.quadraticCurveTo(0,-3-length*.5,0,-3);
      g.fillStyle=color(side<0?.86:1.06);g.fill();
    }
    stroke([0,-3],[bend*.48,-3-length*.73],.72,color(1.38));
    g.restore();
  }
  function shoot(start,angle,length,bright){
    const leaves=[],n=Math.ceil(length/11);
    let p=start;
    for(let i=1;i<=n;i++){
      const t=i/n;
      angle+=r.r(-.18,.18);
      if(p[1]>948 && Math.cos(angle)<0)angle*=.65;
      const q=[p[0]+Math.sin(angle)*length/n,p[1]-Math.cos(angle)*length/n];
      stroke(p,q,2.25-1.45*t,'#604934');
      if(t>.12 && r()<.94)leaves.push([q,angle+(i%2?1:-1)*r.r(.45,1.55),bright*(.8+.36*t)]);
      p=q;
    }
    for(const entry of leaves)leaf(...entry);
  }
  function spray(start,end,width,side,bright){
    const [x,y]=start,dx=end[0]-x,dy=end[1]-y;
    const angle=Math.atan2(dx,-dy);
    let p=start;
    for(let j=1;j<=12;j++){
      const t=j/12,arc=Math.sin(t*Math.PI);
      const q=[x+t*dx-37*side*arc+r.r(-6,6),y+t*dy+12*arc+r.r(-7,7)];
      stroke(p,q,width*(1-t)+1.5,'#46372a');
      if(j>2){
        const a=angle+(j%2?1:-1)*r.r(.46,1.18);
        shoot(q,a,r.r(92,177)*(1.16-.47*t),bright*r.r(.78,1.14));
        if(j===12)shoot(q,angle,r.r(74,103),bright);
      }
      p=q;
    }
  }
  let p=[512,1013];
  for(let i=1;i<=15;i++){
    const side=i%2?1:-1, t=i/15;
    const q=[512-29*Math.sin(t*8)+r.r(-9,9),1013-793*t];
    stroke(p,q,15.5-13*t,'#423428');
    stroke([p[0]+2,p[1]],[q[0]+2,q[1]],3.7-3*t,'#80694c');
    if(i>1){
      const x=q[0]+side*r.r(248,344)*(1.22-.84*t*t);
      const y=Math.max(141,q[1]-r.r(75,244));
      spray(q,[x,y],7.7-4*t,side,.78+.25*t);
    }
    p=q;
  }
  return {image};
}
