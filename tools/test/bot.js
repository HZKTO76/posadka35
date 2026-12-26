window.K=(...c)=>{__K.clear();c.forEach(x=>__K.add(x))};
window.botPick=3;
window.log=[];let lastO='',T0=0;
window.walk=(x0,z0,x1,z1,r=.35,lim=400)=>{const K=(i,j)=>i*100000+j,S=.5,N=lim/S|0,q=[[0,0]],seen=new Map([[K(0,0),null]]);let h=0,hit=null;const ok=(x,z)=>walkW.free(x,z,r);while(h<q.length){const [i,j]=q[h++],x=x0+i*S,z=z0+j*S;if(Math.hypot(x-x1,z-z1)<1){hit=[i,j];break}for(const [a,b] of [[1,0],[-1,0],[0,1],[0,-1]]){const I=i+a,J=j+b,k=K(I,J);if(seen.has(k)||Math.abs(I)>N||Math.abs(J)>N)continue;if(!ok(x0+I*S,z0+J*S))continue;seen.set(k,[i,j]);q.push([I,J])}}if(!hit)return null;const o=[];for(let c=hit;c;c=seen.get(K(...c)))o.push([x0+c[0]*S,z0+c[1]*S]);return o.reverse()};
window.sim=async(maxT,o={})=>{ // прогон логики без отрисовки
  const G=__G,S=G.story,dt=1/30;G.noRender=1;let t=0,ob='',stuck=0,lp=null,drv=G.bd;const DM=await import('./js/ai.js');window.walkW=await import('./js/world.js');if(!drv){const ai=G.hero.ai;drv=G.bd=new DM.Drv(G,G.hero);G.hero.ai=ai}
  const L=m=>log.push(`${t.toFixed(0)}с ${m}`);let lvl=0;
  const start=G.S.m;let frames=0;
  while(t<maxT){
    if(o.until&&o.until())break; if(o.done!==undefined&&G.S.m>=o.done)break; if(!S.cur&&S.failed!==undefined&&o.stopFail){L('ПРОВАЛ '+(document.querySelector('.toasts')?.textContent||''));break}
    const P=G.pl,I=G.inp;I.x=I.y=I.thr=I.st=I.hb=I.run=0;I.jump=0;
    const q=document.querySelector('.ch.on button[data-i="'+Math.min(botPick,document.querySelectorAll('.ch.on button').length-1)+'"]');if(q){L('выбор '+q.textContent);q.click()}
    if(!document.getElementById('panel').hidden){const b=[...document.querySelectorAll('#panel button')].pop();L('окно '+b.textContent);b.click();G.paused=false}
    if(G.cut){if(frames%6===0&&!(window.pics&&(G.stage.sh||(G.cut._f=(G.cut._f||0)+6)<48)))S.nx=1}
    else if(P.mode==='car'&&P.car&&!P.car.crashing){const m=G.markers.find(m=>m.id!=='story')||o.free&&G.markers[0]||(G.blips.get('riv')?{x:G.blips.get('riv').o.pos.x,z:G.blips.get('riv').o.pos.z,ram:1}:null)||(G.blips.get('t')?{x:G.blips.get('t').o.pos.x,z:G.blips.get('t').o.pos.z,tail:1}:null);const c=P.car;drv.c=c;
      const w=document.querySelector('.obj').textContent;
      if(m){const d=Math.hypot(m.x-c.pos.x,m.z-c.pos.z);if(drv.m!==m.id+'|'+(m.x|0)+(m.z|0)&&!m.ram&&!m.tail||!drv.p||drv.done||(m.ram||m.tail)&&frames%60===0||drv.stk>2){drv.m=m.id+'|'+(m.x|0)+(m.z|0);drv.to(m.x,m.z);drv.stk=0;drv.lane=o.lane??1.2;drv.pass=1;drv.al=8}
        drv.lane=/блоками|балкой|столбом|кордон/.test(w)?0:(o.lane??1.2);drv.vmax=o.v||22;drv.pw=1;drv.ram=/переезд/.test(w)?1:0;if(!m.ram&&!m.tail&&m.id!=='cp'&&d<70)drv.vmax=Math.min(drv.vmax,Math.sqrt(8*Math.max(0,d-4))+3);if(m.tail)drv.vmax=d<38?5:d<60?11:19;if(G.gateNear)drv.vmax=9;drv.pass=1;
        if(d<22&&!m.ram&&!m.tail){const a=drv.steerTo(m.x,m.z,1.2);drv.drive(d<7&&/ГСК|АЗС|школ|Свободы|Замер|радиоузел/.test(w)?0:Math.abs(a)>1?4:Math.max(4,Math.min(m.id==='cp'?11:99,d*.6)));if(d<8&&/ГСК|АЗС|школ|Свободы|Замер|радиоузел/.test(w))c.brk=1;if(Math.abs(a)>1.8&&!(drv.rev>0)&&c.speed<5&&d>7&&frames%90===0)drv.rev=1.5;if(c.speed<.3&&d>7){if((stuck+=dt)>2){drv.rev=1;stuck=0}}if(drv.rev>0){drv.rev-=dt;c.thr=-1;c.steerIn=-c.steerIn}}
        else if(m.ram&&d<30){drv.steerTo(m.x,m.z,1.2);drv.drive(24)}
        else drv.update(dt);
        I.thr=c.thr-(c.brk&&c.speed>1?1:0);I.st=c.steerIn;I.analog=1;
        if(/балкой|столбом/.test(w)){c.dropT=.12;drv.low=1}else if(drv.low){drv.low=0;c.dropT=.03}else if(o.drop!==undefined)c.dropT=o.drop;
      } else if(/Осмотри|Поднимись|Подойди/.test(w)&&P.car.speedAll()<3){P.leave()} else if(G.police.lvl){if(!drv.p||drv.done||drv.m!=='esc'||drv.stk>2){drv.stk=0;drv.m='esc';const a=Math.random()*6.28;drv.to(P.car.pos.x+Math.cos(a)*700,P.car.pos.z+Math.sin(a)*700);drv.pass=1}drv.vmax=24;drv.pw=1;drv.update(dt);I.thr=c.thr;I.st=c.steerIn} 
      if(m&&/Осмотри|Поднимись|Подойди|Сфотограф/.test(w)&&Math.hypot(m.x-c.pos.x,m.z-c.pos.z)<45&&c.speedAll()<4&&P.car)P.leave();
      if(m&&/Осмотри|Поднимись|Подойди|Сфотограф/.test(w)&&P.car&&c.speedAll()<9&&Math.hypot(m.x-c.pos.x,m.z-c.pos.z)<45){I.thr=0;c.brk=1;I.hb=1}
    } else if(P.mode==='foot'&&!P.h.rag){const w=document.querySelector('.obj').textContent;let m=G.markers[0];if(/Садись|Сара[йю]/.test(w)&&!/Сфотограф|Подойди|Осмотри/.test(w)){m={x:G.hero.pos.x,z:G.hero.pos.z,car:1}}if(m){const d=Math.hypot(m.x-P.h.pos.x,m.z-P.h.pos.z);const nk=(m.x|0)+'|'+(m.z|0);if(d>6&&(!P.nav||P.nav.k!==nk||P.nav.t<t)){P.nav={k:nk,p:walk(P.h.pos.x,P.h.pos.z,m.x,m.z),i:0,t:t+25}}let ax=m.x,az=m.z;const N=P.nav;if(d>4&&N&&N.k===nk&&N.p){while(N.i<N.p.length-1&&Math.hypot(N.p[N.i][0]-P.h.pos.x,N.p[N.i][1]-P.h.pos.z)<1.6)N.i++;ax=N.p[N.i][0];az=N.p[N.i][1]}G.camYaw=Math.atan2(ax-P.h.pos.x,az-P.h.pos.z)+(P.av||0);I.y=d>(m.car?1.9:.7)?1:0;I.run=d>4;if(m.car&&d<3.3&&P.nearCar()===G.hero)__press('KeyF');if(lp&&frames%15===0){if(Math.hypot(lp[0]-P.h.pos.x,lp[1]-P.h.pos.z)<.5&&d>2.2){P.av=(Math.random()<.5?1:-1)*1.2;P.avT=25}lp=[P.h.pos.x,P.h.pos.z]}lp||=[P.h.pos.x,P.h.pos.z];if(P.avT>0){if(--P.avT===0)P.av=0}if(d>150&&m.x){P.h.pos.x+=(m.x-P.h.pos.x)*.02;P.h.pos.z+=(m.z-P.h.pos.z)*.02}}for(const p of G.peds.list)if(p.foe&&p.st==='fight'&&Math.hypot(p.h.pos.x-P.h.pos.x,p.h.pos.z-P.h.pos.z)<2.2){P.punch();I.y=0}}
    if(G.act?.f&&frames%10===0&&(S.cur||o.start&&S.near))G.act.f();
    G.update(dt);t+=dt;frames++;const w=document.querySelector('.obj').textContent;if(w!==ob){ob=w;L('цель: '+w+' | hp '+(P.hp|0)+' авто '+(G.hero.hp|0))}if(G.police.lvl!==lvl){lvl=G.police.lvl;L('розыск '+lvl)}
    if(!Number.isFinite(G.eye.x)){L('NaN позиция');break}
    if(frames%4===0)await new Promise(r=>setTimeout(r,0));
  }
  G.noRender=0;const r=log.join('\n');log.length=0;return r+`\nитог: ${t.toFixed(0)}с, миссия ${G.S.m}, hp ${G.pl.hp|0}, авто ${G.hero.hp|0}, деньги ${G.S.money}`;
};
