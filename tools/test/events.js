const G=__G,P=G.pl,D=G.cases,h=G.hero;const cr=await import('/home/claude/game/site/js/case_run.js'),{Drv}=await import('/home/claude/game/site/js/ai.js');
G.story.mk=0;G.S.m=6;G.S.money=5000;G.off_ev=1;D.can=()=>false;const ids=(process.env.EV||Object.keys(cr.EV).join()).split(',');const LOG=console.log;const err=[];const ce=console.log;console.log=(...a)=>{if(/ERR|случай/.test(String(a[0])))err.push(a.join(' ').slice(0,300));ce(...a)};const cw=console.warn;console.warn=(...a)=>{ce('WARN',...a.map(x=>x?.stack?x.stack.slice(0,300):x))};
const near=WD.nearest,D2=(a,b,c,d)=>Math.hypot(a-c,b-d);const tele=(x,z,r=0)=>{const q=near(x,z,true);if(P.car!==h){if(P.car)P.leave(1);}let qx=q.x,qz=q.z;G.show(h,qx-q.uz*1.8+q.ux*r,qz+q.ux*1.8+q.uz*r,Math.atan2(q.ux,q.uz),{drop:.05});if(P.car!==h)P.sit(h);G.eye.copy(h.pos);};
G.ui.sub=(w,t)=>{if(t)ce('     '+w+': '+t)};G.ui.obj=t=>{G.ui._o=t;if(t)ce('     ▶ '+t)};G.ui.choice=async(q,l)=>{const k=+(process.env.CH||1);ce('   выбор: '+l[Math.min(k,l.length-1)]);await new Promise(r=>setTimeout(r,0));return Math.min(k,l.length-1)};const res=[];const bot={};
for(const id of ids){for(const v of (process.env.VAR||'0').split(',')){
 const POS={rels:[-150,60],pes:[-330,500],kos:[384,-900],shaur:[700,40],kros:[640,40],svad:[600,40],avt:[100,-220],moroz:[60,-226],roj:[60,-226]}[id]||[60,-226];G.police.clear();G.police.off=0;P.hp=100;G.ending=0;G.setHour({kos:22,gst:23,bat:18}[id]??14);G.setWx({gst:'storm',kyuv:'rain'}[id]||'cloud',1);G.trS=undefined;G.trT=200;G.train.g.visible=false;G.S.ev={[id]:+v};D.last=[];tele(...POS);if(id==='kot'){P.leave(1);P.stand(h.pos.x+40,h.pos.z,0);}for(let i=0;i<20;i++)G.update(1/30);
 let c=null;for(let k=0;k<14&&!c;k++){c=D.run(id,1);await 0;await 0;await new Promise(r=>setTimeout(r,2));if(c.dead){c=null;tele(POS[0]+(k%5)*60-120,POS[1]+(k%3)*50-50);for(let i=0;i<5;i++)G.update(1/30);}}
 if(!c){res.push(id+' v'+v+': НЕ ЗАПУСТИЛСЯ');ce(id,'не запустился');continue}
 ce('=== '+id+' v'+v,'в',c.x|0,c.z|0,'актёров',c.act.length,'машин',c.cars.length);let t=0,pt=0,tt=0,ai=null,last='',goalT=0;
 while(!c.dead&&t<(+process.env.T||240)){t+=1/30;const a=G.act;
  if(a?.t&&a.t!==last){last=a.t;ce('   ['+t.toFixed(0)+'с] '+a.t+(a.f?'':' (нельзя)'))}
  if(a?.f&&!/Гараж|Малярка|Перекусить|Починить|миллим/.test(a.t)&&(pt-=1/30)<0){pt=.5;a.f();}
  const act=c.act[0],m=G.markers.find(q=>q.id==='case'),b=G.blips.get('case');if(process.env.DRY)c;
  if((tt-=1/30)<0){tt=1.2;
   if(id==='kyuv'&&c.cars[0]&&t>5){const k=c.cars[0];if(!c.saved_&&!P.h.rag&&act&&!act.p.on){if(P.car)P.leave(1);const q=P.door(k,1);P.h.rag=null;P.stand(q.x,q.z,0);c.saved_=0;}else if(act?.p.on&&P.mode==='foot'){P.stand(k.pos.x+16,k.pos.z,0);} }
   else if(id==='rels'){if(!c.on){const k=c.cars[0];tele(k.pos.x-k.fwd.x*70,k.pos.z-k.fwd.z*70);}if(c.on&&c.cars[0]&&!c.p1){const k=c.cars[0];c.p1=1;const f=k.fwd;G.show(h,k.pos.x-f.x*14,k.pos.z-f.z*14,k.yaw,{drop:0});P.car!==h&&P.sit(h);ai='push';}}
   else if(id==='blog'&&c.on&&act){const q=near(act.pos.x,act.pos.z,true),y=Math.atan2(q.ux,q.uz);const f={x:Math.sin(y),z:Math.cos(y)};if(!c.run||c.run<t-14){c.run=t;G.show(h,q.x,q.z,y,{drop:0});const o=(act.pos.x-q.x)*-f.z+(act.pos.z-q.z)*f.x,K=o>0?o-1.75:o+1.75;const rx=-f.z,rz=f.x;h.place(q.x-f.x*60+rx*K,q.z-f.z*60+rz*K,y);h.v.set(f.x*18.5,0,f.z*18.5);h.W4.forEach(w=>w.om=18.5/h.wr);h.gear=3;P.car!==h&&P.sit(h);ai='str';}}
   else if(id==='vor'&&act){const v2=c.act[1];if(v2&&v2.on&&v2.tg){if(P.car)P.leave(1);P.stand(v2.pos.x+1,v2.pos.z,0);}else if(b){if(P.car)P.leave(1);P.stand(act.pos.x+1.2,act.pos.z+.6,0);}}
   else if(/brig|bat|dvo|pes|kos/.test(id)&&!c.on&&act){if(P.car)P.leave(1);const o=id==='pes'?c.pets[0]:act;const q=id==='kos'?{x:c.x+2.2,z:c.z}:id==='brig'?{x:act.pos.x+.8,z:act.pos.z}:{x:o.pos.x+1.4,z:o.pos.z};P.stand(q.x,q.z,0);}
   else if(id==='dvo'&&c.on&&b){tele(act.pos.x,act.pos.z);}
   else if(id==='pes'&&c.on&&/Байкал идёт/.test(c.G.ui._o||'')){tele(c.pets[0].pos.x,c.pets[0].pos.z);}
   else if(id==='kot'){if(!c.on)P.stand(h.pos.x+3,h.pos.z,0);else if(P.car!==h&&t>6)P.sit(h),ai='slow';}
   else if(id==='kol'&&m){if(P.car)P.leave(1);P.stand(m.x+.8,m.z,0);}
   else if(id==='gst'&&!m){const k=c.cars[0];if(k&&!k.off_){const q=near(k.pos.x-k.fwd.x*40,k.pos.z-k.fwd.z*40,true);h.place(q.x,q.z,k.yaw);h.v.copy(k.v);P.car!==h&&P.sit(h);}else if(m)0;}
   else if(id==='gst'&&m){if(P.car)P.leave(1);P.stand(m.x,m.z,0);}
   else if(m){goalT+=1.2;const d=D2(m.x,m.z,G.eye.x,G.eye.z);if(d>70&&id!=='ded'){if(id==='kur'||id==='div'||goalT>+(process.env.GT||16)){tele(m.x+30,m.z+30);}}if(ai!=='go'||!bot.a?.p||bot.a.done){bot.a=Object.assign(Object.create(Drv.prototype),{G,c:h,p:null,s:0,lane:1.5,off:0,st:0,rev:0,block:0});bot.a.to(m.x,m.z,{set:{vmax:id==='div'?9.5:17,pass:1,pw:1,al:7}});ai='go';}}
   else if(/akb|pog/.test(id)&&c.on&&b){const k=c.cars[0];if(k&&k.speedAll()>1){const q=k.pos;h.place(q.x+k.fwd.x*9,q.z+k.fwd.z*9,k.yaw+1.57);h.v.set(0,0,0);P.car!==h&&P.sit(h);ai=null;}}
   else if(id==='ded'&&!c.on&&c.cars[0]){const k=c.cars[0];if(D2(k.pos.x,k.pos.z,h.pos.x,h.pos.z)>8)tele(k.pos.x-k.fwd.x*7,k.pos.z-k.fwd.z*7);}else if(act&&!c.on&&b){ai=null;if(!a||a.f===undefined){const car=!/ped/.test('');if(P.car!==h||D2(act.pos.x,act.pos.z,G.eye.x,G.eye.z)>7)tele(act.pos.x,act.pos.z);}}
   else if(c.on&&P.car===h&&act&&act.p.on&&D2(act.pos.x,act.pos.z,G.eye.x,G.eye.z)>8&&/shaur|roj|svad|avt|moroz|dtp|kur|div|ded/.test(id)&&!m){tele(act.pos.x,act.pos.z);}
  }
  P.god=1;G.inp.thr=0;G.inp.st=0;G.inp.hb=0;
  const u=P.update.bind(P);P.update=dt=>{u(dt);delete P.update;if(P.car===h){if(ai==='go'&&bot.a?.p&&m){h.play=0;bot.a.update(dt);if(D2(m.x,m.z,h.pos.x,h.pos.z)<m.r-1){h.thr=0;h.brk=1;}}else if(ai==='push'){h.brk=0;h.thr=h.speed<7?.7:0;const k=c.cars[0];if(k&&!c.dead&&bot){const f=k.fwd;if((h.pos.x-k.pos.x)*f.x+(h.pos.z-k.pos.z)*f.z>-1)h.thr=0;}if(/Вытол/.test(G.ui._o||'')===false&&t>30)ai=null;}else if(ai==='str'){h.brk=0;h.thr=h.speed<18.5?.8:0;h.steerIn=0;}else if(ai==='slow'){h.brk=0;h.thr=t>42?0:h.speed<6?.3:0;h.brk=t>42?1:0;}else{h.thr=0;h.brk=1;}}};
  const S=G.stage;if(S.sh)S.sh.t+=0;
  G.update(1/30);await 0;if((t*30|0)%6===0)await new Promise(r=>setTimeout(r,0));
  if(G.pl.h.pos.x!==G.pl.h.pos.x||h.pos.x!==h.pos.x){ce('NaN!');break}
 }
 const st=`${id} v${v}: ${c.dead?'конец':'ТАЙМАУТ'} t=${t.toFixed(0)} on=${c.on} done=${c.done||0} деньги=${G.S.money} роз=${G.police.lvl} хвост: м${G.markers.filter(m=>m.id==='case').length} б${[...G.blips.keys()].filter(k=>/case/.test(k)).length} keep=${G.traffic.cars.filter(c=>c.keep).length}/${G.police.cars.filter(c=>c.keep).length} own=${G.peds.list.filter(p=>p.own==='case'&&!p.spec).length} pass=${h.pass?1:0} w=${c.w.length} fires=${G.stage.fires.length}`;ce(st);res.push(st);G.S.money=5000;
 for(let i=0;i<240;i++){G.update(1/30);if(i%20===0)await new Promise(r=>setTimeout(r,0));}D.abort();if(P.car===h)0;
}}
ce('\n'+res.join('\n'));ce('ошибок',err.length,[...new Set(err)].join('\n'));
