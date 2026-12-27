// Торцы, оконные переплёты, уплотнители и внутренняя штамповка видны
// при открывании. Добавляем в MI_1 своей панели, без новых вызовов отрисовки.
import {readFileSync,writeFileSync} from 'node:fs';
import {join} from 'node:path';
import {Vector3,MathUtils} from 'three';
import {TYPES} from '../../js/car.js';
import {Mesher,hull,gapsOf,openings} from '../../js/carmodel.js';
import {refine} from './refine.mjs';

const {lerp}=MathUtils;
const rubber=[.015,.017,.020],primer=[.064,.074,.079],steel=[.295,.314,.333];
const trim=[.037,.041,.045],liner=[.026,.024,.022],black=[.005,.006,.007];
const across=new Vector3(1,0,0),up=new Vector3(0,1,0);
const tube=(M,pts,size,side,c,r=.49,m=.28,thickness=size)=>
  M.loft(pts,size,thickness,side,c,r,m,6,.57);

function door(M,T,H,index){
  const s=index%2?-1:1,back=index>11;
  const [a,b,c]=gapsOf(T),from=back?b:a,to=back?c:b;
  const edge=(y,z)=>s*((H.w+H.prof(y,z,'s'))*H.taper(z)-.009);
  const yb=T.belt;
  for(const z of [from-.004,to+.004]){
    M.grid(3,14,(u,v)=>{
      const y=lerp(.207,yb,v);
      return [lerp(edge(y,z),s*(H.w-.082),u),y,z,u<.5?primer:rubber];
    },primer,.48,.41,{flip:z<to+.01});
    const gasket=Array.from({length:14},(_,i)=>{
      const y=lerp(.22,yb-.023,i/13);
      return [s*(H.w-.055-.004*Math.sin(Math.PI*i/13)),y,z];
    });
    tube(M,gasket,.011,across,black,.8,.03);
  }
  for(const y of [.209,yb-.004]){
    M.grid(14,2,(u,v)=>{
      const z=lerp(from-.003,to+.003,u);
      return [lerp(edge(y,z),s*(H.w-.079),v),y,z];
    },trim,.43,.37);
  }
  const x=s*(H.w-.054);
  for(const y of [yb-.55,yb-.15]){
    M.box(x,y,from-.011,.044,.066,.035,primer,.41,.49);
    M.cyl([x,y-.037,from],[x,y+.037,from],.008,.008,steel,.4,.75,8);
    for(const k of [-1,1])
      M.cyl([x,y+.021*k,from+.005],[x,y+.021*k,from+.010],.006,.006,steel,.41,.67,6);
  }
  const latch=yb-.19;
  M.box(x,latch,to+.002,.044,.091,.011,steel,.42,.58);
  M.box(x,latch,to-.004,.031,.024,.006,black,.56,.18);
  for(const k of [-1,1])M.cyl([x,latch+k*.031,to],[x,latch+k*.031,to-.005],.005,.005,primer,.38,.58,8);
  M.box(x,.321,to-.0005,.025,.051,.009,[.39,.009,.004],.32,.1);
  // Кромка стекла соединяется с неподвижной стойкой по своему срезу.
  const frame=(z,t)=>[s*lerp(H.w-.077,H.w*(T.box?.725:.69),t),lerp(yb,T.H-.043,t),z];
  const first=t=>back?b+.01*t-.011:lerp(Math.min(H.z0-.055,a-.027),H.z1-.049,t);
  const last=t=>back?c+(T.wagon?-.017+.07*t:.044+.06*t):b+.01*t+.011;
  for(const edgeZ of [first,last]){
    const rail=Array.from({length:8},(_,i)=>frame(edgeZ(i/7),i/7));
    tube(M,rail,.021,across,trim,.37,.36,.023);
    tube(M,rail.map(([x,y,z])=>[x+s*.009,y,z]),.005,across,rubber,.51,.08,.022);
  }
  tube(M,[frame(first(1),1),frame(last(1),1)],.019,across,rubber);
  tube(M,[frame(first(0),0),frame(last(0),0)],.019,across,rubber,.5,.07,.014);
}

function cavities(M,T,H){
  if(T.police){
    const y=T.H+.115,z=(H.z1+H.z2)*.5+.2;
    M.box(0,y+.056,z,1.063,.009,.209,trim,.44,.58);
    M.box(0,y,z,.049,.116,.211,rubber,.49,.12);
    for(const s of [-1,1]){
      M.box(s*.382,y-.107,z,.112,.046,.141,rubber,.63,.03);
      M.box(s*.521,y,z,.013,.112,.207,primer,.4,.45);
      for(const d of [-1,1]){
        for(let i=0;i<8;i++){
          const x=s*(.038+i*.066);
          M.box(x,y,z+d*.101,.007,.108,.004,trim,.32,.36);
          for(let j=1;j<=3;j++){
            const lens=s>0?[.044,.089,.46]:[.49,.046,.031];
            M.box(x+s*.033,y-.055+.0275*j,z+d*.101,.059,.003,.003,lens,.17,.19);
          }
        }
        M.box(s*.268,y-.052,z+d*.102,.503,.009,.011,black,.49,.29);
        for(const x of [.03,.5])
          M.cyl([s*x,y+.059,z+d*.077],[s*x,y+.064,z+d*.077],.005,.005,steel,.35,.64,6);
      }
    }
  }
  const [a,b,c]=gapsOf(T);
  for(const s of [-1,1]){
    const x=s*(H.w-.075);
    M.box(x,.211,(a+c)*.5,.078,.041,a-c+.034,primer,.5,.31);
    for(const z of [a,b,c]){
      const y=T.belt;
      M.box(x,y*.5+.11,z,.061,y-.196,z===b?.047:.033,trim,.48,.38);
      M.box(x+s*.030,y-.19,z,.009,.072,.031,primer,.43,.58);
      for(const k of [-1,1])
        M.cyl([x+s*.032,y-.19+.016*k,z],[x+s*.05,y-.19+.016*k,z],.004,.004,steel,.44,.57,8);
      M.cyl([x+s*.05,y-.206,z],[x+s*.05,y-.174,z],.004,.004,steel,.42,.63,8);
    }
    tube(M,[[x,.233,a],[x,.233,b],[x,.233,c]],.024,across,rubber,.71,.01,.014);
  }
  const floor=T.wagon?.49:T.hatch?.51:.55;
  const w=H.w-.17,end=-H.hl+.09,back=-1.06,len=back-end;
  M.box(0,floor-.022,end+len/2,2*w,.044,len,liner,.93,0);
  M.box(0,(floor+T.belt)*.5,back,2*w,T.belt-floor,.032,trim,.87,0);
  const recess=openings(T).r[0][0]-.027;
  for(const s of [-1,1]){
    M.box(s*(w-.024),(floor+T.belt)*.5,end+len/2,.049,T.belt-floor-.035,len,liner,.94,.01);
    M.box(s*(w+recess)*.5,(floor+T.belt)*.5,end,w-recess,T.belt-floor-.03,.044,trim,.59,.13);
    const rail=[[s*recess,floor+.018,end],[s*recess,T.belt-.09,end],
      [s*(w-.023),T.belt-.053,end+.045],[s*(w-.023),T.belt-.053,back]];
    tube(M,rail,.024,across,rubber,.75,.01);
    for(let i=0;i<5;i++)M.box(s*(.08+i*.097),floor+.002,end+len/2,.015,.005,len*.87,trim,.88,.01);
    M.box(s*.338,floor+.017,end+.16,.075,.015,.03,primer);
    M.cyl([s*.31,floor+.03,end+.16],[s*.366,floor+.03,end+.16],.006,.006,steel,.4,.68,10);
  }
  M.box(0,floor+.011,end,recess*2,.027,.053,trim);
  M.box(0,floor+.026,end,.096,.023,.042,steel,.47,.49);
}
function boot(M,T,H){
  const w=openings(T).r[0][0]-.048;
  const bottom=T.wagon?.526:T.box?.571:T.hatch?.541:.588;
  const rear=-H.hl+.067;
  const high=Math.min(T.belt-.038,H.deck(-H.hl)-.037);
  M.box(0,(bottom+high)*.5,rear,w*2,high-bottom,.036,trim,.81,.04);
  M.box(0,bottom+.025,rear+.014,.076,.047,.023,steel,.41,.57);
  for(const s of [-1,1]){
    const x=s*(w-.027);
    for(const y of [bottom+.03,high-.03])
      M.cyl([x,y,rear+.017],[x,y,rear+.021],.009,.009,black,.39,.45,10);
    const z=H.z3-.055;
    if(!T.wagon)tube(M,[[x,high,rear],[x,high+.016,rear+.058],[x,T.trunk-.04,z]],.038,across,primer);
    if(T.hatch||T.wagon){
      const top=[s*(H.w*.667),T.H-.062,H.z2];
      const foot=[s*(H.w-.13),T.belt-.006,H.z3];
      tube(M,[foot,top],.041,across,trim);
      const a=foot.map((v,i)=>lerp(v,top[i],.28)),b=foot.map((v,i)=>lerp(v,top[i],.71));
      M.cyl(a,b,.012,.012,black,.38,.41,10);
    }
  }
}
function stiffeners(M,T,H){
  // Штампованные рёбра с тыльной стороны капота выполняются вместе с ним.
  const at=(u,v,t)=>{const z=lerp(H.z0+.097,H.hl-.124,v),x=u*(H.w-.179);
    return [x,H.deck(z)-.019-t-.009*u*u,z]};
  for(const s of [-1,1]){
    for(const y of [0,1])tube(M,Array.from({length:9},(_,i)=>at(s*i/8,y,.003)),.022,up,primer,.53,.41,.033);
    for(const f of [v=>s,v=>s*(1.-v*.87)]){
      tube(M,Array.from({length:18},(_,i)=>at(f(i/17),i/17,0)),.021,up,trim,.59,.36,.046);
    }
  }
  const [x,y,z]=at(0,1,.006);
  M.box(x,y,z,.126,.022,.071,primer,.49,.53);
  for(const j of [-1,1])M.cyl([x+j*.047,y,z],[x+j*.047,y-.016,z],.007,.007,steel,.38,.51,6);
}

// P35M хранит оси UE и линейный цвет. Сохраняем UV, нормали и порядок
// исходных вершин, включая маски тонировки и краски тюнинга.
function detail(M){
  const g=M.out(30);
  const {position:p,normal:n,color,rm}=g.attributes;
  const v=Buffer.alloc(36*p.count),ix=Buffer.alloc(4*p.count);
  for(let i=0;i<p.count;i++){
    const a=i*36;
    const values=[p.getZ(i)*100,-p.getX(i)*100,p.getY(i)*100,n.getZ(i),-n.getX(i),n.getY(i),-12-rm.getX(i),-12-rm.getY(i)];
    if(!values.every(Number.isFinite)||Math.hypot(...values.slice(3,6))<.99)throw Error('Неверная нормаль отделки '+i);
    values.forEach((x,k)=>v.writeFloatLE(x,a+k*4));
    for(let j=0;j<3;j++)v[a+32+j]=Math.round(255*color.array[i*3+j]);
    v[a+35]=255;
    ix.writeUInt32LE(i,i*4);
  }
  g.dispose();
  return refine(v,ix);
}

export function lined(T,part,raw){
  const H=hull(T),M=new Mesher();
  if(part===0)cavities(M,T,H);
  else if(part===1)stiffeners(M,T,H);
  else if(part>=10&&part<=13)door(M,T,H,part);
  else if(part===14)boot(M,T,H);
  else return raw;
  const [v,indices]=detail(M);
  const count=raw.readUInt32LE(8);
  let pos=12;
  for(let i=0;i<=count;i++){
    const fresh=i===count;
    const id=fresh?1:raw.readUInt32LE(pos),nv=fresh?0:raw.readUInt32LE(pos+4),ni=fresh?0:raw.readUInt32LE(pos+8);
    const start=pos+(fresh?0:12),at=start+nv*36,end=at+ni*4;
    if(id===1){
      const prefix=Buffer.from(raw.subarray(0,pos)),section=Buffer.alloc(12);
      if(fresh)prefix.writeUInt32LE(count+1,8);
      section.writeUInt32LE(1,0);
      section.writeUInt32LE(nv+v.length/36,4);
      section.writeUInt32LE(ni+indices.length/4,8);
      for(let k=0;k<indices.length;k+=4)indices.writeUInt32LE(indices.readUInt32LE(k)+nv,k);
      return Buffer.concat([prefix,section,raw.subarray(start,at),v,raw.subarray(at,end),indices,raw.subarray(end)]);
    }
    pos=end;
  }
}

export function addLining(dir){
  const {vehicles}=JSON.parse(readFileSync(join(dir,'runtime/world.json')));
  const workshop={0:'base',1:'hood',10:'doorFL',11:'doorFR',12:'doorRL',13:'doorRR',14:'boot'};
  for(const {type,body} of vehicles){
    for(const [id,name] of Object.entries(workshop)){
      for(const suffix of body==='saray'?[id,name]:[id]){
        const file=join(dir,'panels',body+'_'+suffix+'.p35');
        const data=lined(TYPES[type],Number(id),readFileSync(file));
        writeFileSync(file,data);
      }
    }
  }
}
