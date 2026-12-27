// Низкий ярус обочин Харовска. Все размеры в метрах Three, Y вверх.
// Краски в sRGB, Writer запишет линейный RGB. Каждая куртина — одна секция.
import * as T from 'three';

const up=new T.Vector3(0,1,0);
const radial=(a,r,y=0)=>new T.Vector3(r*Math.cos(a),y,r*Math.sin(a));
const at=(p,a,r,y=0)=>p.clone().add(radial(a,r,y));
const tint=(c,k)=>c.clone().multiplyScalar(k);
const hue=hex=>new T.Color(hex);
const golden=Math.PI*(3-Math.sqrt(5));

function patch(kind) {
  // Свой генератор, чтобы версии моделей не зависели от порядка экспорта города.
  let seed=0x35a0+kind*6113;
  const random=(min=0,max=1)=>{
    seed=(Math.imul(seed,1664525)+1013904223)>>>0;
    return min+(max-min)*(seed/4294967296);
  };
  const positions=[],colors=[],indices=[],stems=[],sheets=[];
  function face(points,tones,triangles,both=false) {
    // Две стороны не делят нормали. Внутри листа нормали усредняются по изгибу.
    if(both) sheets.push([positions.length/3,points.length]);
    for(let side=0;side<=(both?1:0);side++){
      const base=positions.length/3;
      points.forEach((p,i)=>{
        positions.push(p.x,p.y,p.z);
        colors.push(...tones[i].toArray());
      });
      for(let i=0;i<triangles.length;i+=3){
        indices.push(base+triangles[i],base+triangles[i+1+side],base+triangles[i+2-side]);
      }
    }
  }

  // Объёмный побег с сужением. Вершины общие на трёх гранях для округлого стебля.
  function stem(p,q,r,s,base,tip) {
    const axis=q.clone().sub(p).normalize();
    const u=axis.clone().cross(new T.Vector3(1,0,0)).normalize();
    const v=axis.clone().cross(u);
    const dir=[0,1,2].map(i=>{
      const a=i*Math.PI*2/3;
      return u.clone().multiplyScalar(Math.cos(a)).addScaledVector(v,Math.sin(a));
    });
    stems.push({first:positions.length/3,dir,axis,slope:(r-s)/p.distanceTo(q)});
    face([...dir.map(d=>p.clone().addScaledVector(d,r)),...dir.map(d=>q.clone().addScaledVector(d,s))],
      [base,base,base,tip,tip,tip],[0,1,3,1,4,3,1,2,4,2,5,4,2,0,5,0,3,5]);
  }

  function blade(p,a,h,bend,width,c,curled) {
    const cross=radial(a+Math.PI/2,width/2);
    const base=tint(c,.32),tip=tint(c,1.22).lerp(hue(0xd8bb68),random(.04,.22));
    const end=at(p,a,bend,h);
    const pair=(x,w)=>[x.clone().sub(w),x.clone().add(w)];
    if (!curled) {
      face([...pair(p,cross),end],[base,base,tip],[0,1,2],true);
      return;
    }
    // Сначала лист растёт вверх, затем выворачивается и свисает наружу.
    const knee=at(p,a,.31*bend,h*random(.68,1.03));
    const edge=cross.clone().applyAxisAngle(up,random(-.46,.46)).multiplyScalar(.73);
    face([...pair(p,cross),...pair(knee,edge),end],
      [base,base,tint(c,.76),c,tip],[0,1,2,1,3,2,2,3,4],true);
  }

  function flowers(p) {
    const head=at(p,.78+kind*golden,random(.025,.075),[.302,.349,.322][kind]);
    stem(p,head,.004,.0027,hue(0x485629),hue(0x879a36));
    // Лёгкий наклон корзинки. Неровный венчик одуванчика, отдельные язычковые
    // цветки ромашки или две малые чашечки лугового василька.
    function cup(origin,n,r,low,high,ring) {
      const pts=[origin],tones=[hue(low)],ix=[];
      for(let i=0;i<n;i++){
        const a=2*Math.PI*i/n;
        const d=r*(i%2?1:.76);
        const y=r*(ring?-.18:.46)+d*Math.cos(a)*.28+random(-.002,.002);
        pts.push(at(origin,a,d,y));
        tones.push(tint(hue(high),random(.75,1)));
        ix.push(0,1+(i+1)%n,1+i);
      }
      face(pts,tones,ix,true);
    }
    if (kind===0) cup(head,14,.031,0xe0850d,0xffe52c,false);
    if (kind===1) {
      for (let i=0;i<8;i++) {
        const a=2*Math.PI*i/8;
        const petal=b=>at(head,b,.032,.005*Math.cos(b)+random(-.007,.002));
        face([head,petal(a+.24),petal(a-.24)],[hue(0xa79d5c),hue(0xfffef2),hue(0xe5ebf4)],[0,1,2],true);
      }
      cup(at(head,0,0,.004),6,.011,0xffc21a,0xd98c0d,true);
    }
    if (kind===2) {
      const fork=p.clone().lerp(head,.75);
      const side=at(fork,-.15,.048,.049);
      stem(fork,side,.002,.0017,hue(0x657133),hue(0x799055));
      for (const q of [side,head]) cup(q,6,.022,0x39285e,0x9381f2,false);
    }
  }

  function panicle(p,a,h) {
    const top=at(p,a,random(.055,.12),h);
    const straw=hue(0xb59e55);
    stem(p,top,.0042,.0018,hue(0x4e5228),straw);
    for(let i=0;i<7;i++){
      const b=a+golden*i;
      const start=top.clone().lerp(p,.218-.03*i);
      const r=.048-.005*i;
      const left=at(start,b-.17,r,.051),right=at(start,b+.17,r,.061);
      face([start,left,right],[straw,hue(0xb79b4c),hue(0xe5d594)],[0,1,2],true);
    }
    blade(p.clone().lerp(top,.38),a+1.4,.065,.13,.016,hue(0x93a64f),true);
  }

  function grass() {
    const tall=kind===3;
    const greens=[0x71933a,0x789249,0x779635,0x99a14a];
    const groups=tall?6:9;
    for(let i=0;i<groups;i++){
      const a=i*golden+random(-.28,.28);
      const p=radial(a,.36*Math.sqrt((i+.3)/groups),-.027);
      const c=tint(hue(greens[kind]),random(.66,1.15));
      const h=tall?random(.33,.54):random(.17,.31);
      // Розетки с общим корнем, внутри каждой — разновозрастные побеги.
      for(let j=0;j<(tall?8:7);j++) {
        const dir=a+j*golden+random(-.49,.49);
        const origin=at(p,dir,random(.006,.053));
        const wide=j===0;
        const leaf=random()<.11 ? hue(0xb79e58) : tint(c,random(.78,1.13));
        blade(origin,dir,h*random(.72,1.17),random(.035,.17)*(wide?1.28:.81),
          wide?random(.025,.038):random(.015,.029),leaf,wide);
      }
      if (!i && !tall) flowers(p);
      if (tall && i%2===0) panicle(p,a,[.68,.61,.55][i/2]);
    }
  }

  function shrub() {
    const bark=hue(0x4a3527),twig=hue(0x81623e),shoot=hue(0x798238);
    function spray(p,q,angle,n) {
      stem(p,q,.006,.0024,twig,shoot);
      for(let j=0;j<n;j++){
        // Очерёдные листья, сгиб по центральной жилке, подогнутые края.
        const t=(j+1)/n;
        const root=p.clone().lerp(q,t);
        const dir=angle+(j%2?1:-1)*random(.62,1.82);
        const size=random(.121,.195)*(1.24-.32*t);
        const rise=random(-.065,.06)+t*.034;
        const tip=at(root,dir,size,rise);
        const mid=at(root,dir,size*.53,rise*.58-.023);
        const w=radial(dir+Math.PI/2,size*random(.31,.49),random(-.016,.016));
        const c=tint(hue(random()<.08?0xbb9843:0x709339),(.28+.83*root.y)*random(.73,1.15));
        face([root,mid.clone().sub(w),tip,mid.clone().add(w)],
          [tint(c,.45),tint(c,.8),tint(c,1.32),c],[0,1,2,0,2,3],true);
      }
    }
    for(let i=0;i<8;i++){
      const a=i*golden+random(-.23,.23);
      const p=radial(a,random(.025,.107),-.046);
      const knee=at(p,a,random(.032,.127),random(.124,.27));
      const crown=radial(a,.077+i*.04,1.02-.062*i+random(-.07,.02));
      stem(p,knee,.018,.011,bark,twig);
      stem(knee,crown,.011,.004,twig,shoot);
      for(let j=0;j<4;j++){
        const start=knee.clone().lerp(crown,j*.31);
        const dir=a+(j%2?1:-1)*random(.7,1.88);
        const end=at(start,dir,random(.12,.21),random(.014,.154));
        spray(start,end,dir,j===1?4:5);
      }
    }
  }

  function gravel() {
    // Сколотые грани с плоскими нормалями. Низ уходит в грунт.
    for(let i=0;i<6;i++){
      const a=i*golden;
      const p=radial(a,.37*Math.sqrt((i+.18)/6),-.009);
      const h=[.055,.033,.026,.02,.015,.012][i];
      const c=hue([0x918474,0x807a74,0xa99f8f,0x6d6a62,0xa0957d,0x72675c][i]);
      const n=i<2?4:3;
      const ring=[],top=[];
      for(let j=0;j<n;j++){
        const b=a+j*2*Math.PI/n+random(-.22,.22);
        const d=radial(b,h*random(1.04,1.77));d.z*=.74;
        ring.push(p.clone().add(d));
        top.push(p.clone().addScaledVector(d,random(.48,.88)).add(radial(a,.15*h,.009+h*random(.64,1))));
      }
      const base=tint(c,.38);
      for(let j=0;j<n;j++){
        const k=(j+1)%n;
        if(i<4) {
          face([ring[j],top[j],ring[k]],[base,c,base],[0,1,2]);
          face([ring[k],top[j],top[k]],[base,c,tint(c,.9)],[0,1,2]);
        } else face([ring[j],at(p,a,.3*h,h+.009),ring[k]],[base,c,base],[0,1,2]);
      }
      if(i<4) for(let j=1;j<n-1;j++) face([top[0],top[j+1],top[j]],[c,tint(c,1.1),c],[0,1,2]);
    }
  }

  if (kind===5) gravel();
  else if (kind===4) shrub();
  else grass();
  const geometry=new T.BufferGeometry();
  geometry.setAttribute('position',new T.Float32BufferAttribute(positions,3));
  geometry.setAttribute('color',new T.Float32BufferAttribute(colors,3));
  geometry.setIndex(indices);
  geometry.computeVertexNormals();
  // У конусного побега площадь нижних граней больше. Задаём радиальную
  // нормаль явно, иначе усреднение по площадям затенит одну сторону верхушки.
  for(const {first,dir,axis,slope} of stems) {
    for(let i=0;i<6;i++) {
      const n=dir[i%3].clone().addScaledVector(axis,slope).normalize();
      geometry.attributes.normal.setXYZ(first+i,n.x,n.y,n.z);
    }
  }
  // Разносим стороны на толщину травинки. Иначе при трассировке лучей
  // совпадающие поверхности могут перекрыть друг друга изнанкой.
  const {position,normal}=geometry.attributes;
  for (const [first,n] of sheets) {
    for(let i=first;i<first+2*n;i++) {
      const p=new T.Vector3().fromBufferAttribute(position,i);
      const dir=new T.Vector3().fromBufferAttribute(normal,i);
      p.addScaledVector(dir,.0001);
      position.setXYZ(i,p.x,p.y,p.z);
    }
  }
  const group=new T.Group();
  group.add(new T.Mesh(geometry,new T.MeshStandardMaterial({
    vertexColors:true,roughness:kind===5 ? .89 : .81
  })));
  return group;
}

export function tufts(writer) {
  return Array.from({length:6},(_,i)=>writer.model('tuft_'+i,patch(i)));
}
