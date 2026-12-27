// Тест-драйв ПК. Внутри блока d.drive шаблона traffic_view.html.
// Данные 0–31 заполняет Sample из DrivePreview.cpp, дальше идут девять машин по 16 чисел.
const pack=d.drive;
const [wasm,routes,ground,walls]=await Promise.all([pack.wasm,pack.road,pack.height,pack.solid].map(unzip));
const grids=await Promise.all(pack.bodies.map(unzip));
const {drive,choose,values:v,impact,repair,effects,field,crash,opponent,wheelPlan,wheelShot,panels,sparks}=await driveBridge(wasm,routes,ground,walls,d.cars,grids);
function modal(active){
  keys.clear();debt=0;
  if(active)sound.stop();
  else if(running&&!paused&&!quiet)sound.unlock();
}
const painter=drivePainter(T,pack.lacquer,$,()=>{dirty=true},modal);
const rims=rimLibrary(T,pack.rims,unzip,mats);
const shoes=driveShoes({catalog:pack.rims.slots,$,change:changeWheels,modal});
const damage=crushMaterial(T,field,painter.uniforms);
let stampField=-1,stampAudio=0,trial=-1,testing=false;
let encounter=null;
const trials=['Столб · 70 км/ч','Боковой удар · 58 км/ч','Удар сзади · 70 км/ч','Стена · 70 км/ч','Вдоль ограды · 54 км/ч'];
const clips=Object.fromEntries(await Promise.all(Object.entries(pack.clips).map(async([name,data])=>[name,new Int16Array(await unzip(data))])));
const sound=createEngine(clips);
const person=new T.Group();
const {bones,pieces,motion}=await pilot(T,person,renderer,unzip,pack.driver);
for(const m of pieces)m.bindMode=T.DetachedBindMode;
function hands(steer){
  // Первые 180 ключей движения за рулём записаны из C++ по синусоиде.
  const frame=Math.asin(T.MathUtils.clamp(steer/(.62*.9),-1,1))*90/Math.PI+180;
  const n=Math.floor(frame),mix=frame-n;
  const first=(n%180)*325,next=((n+1)%180)*325;
  const at=i=>motion[first+i]*(1-mix)+motion[next+i]*mix;
  for(let k=0;k<bones.length;k++){
    const i=1+12*k;
    bones[k].matrixWorld.set(at(i),at(i+1),at(i+2),at(i+3),at(i+4),at(i+5),at(i+6),at(i+7),at(i+8),at(i+9),at(i+10),at(i+11),0,0,0,1);
  }
  const blink=motion[Math.floor(v[24]*30%180)*325];
  pieces[1].morphTargetInfluences[0]=pieces[2].morphTargetInfluences[0]=blink;
}
const cars=new Map();
const rotation=V(0,-Math.sin(.42),-Math.cos(.42));
const hemi=scene.children.find(node=>node.isHemisphereLight);
const lights=[-1,1].map(()=>{
  const beam=new T.SpotLight(0xffde9c,0,43,.43,.7,1.7);
  return beam;
});
// Свет на асфальте появляется под тем же углом, что в PosadkaLenses.cpp.
const rearSpots=[-1,1].map(()=>new T.SpotLight(0xff2616,0,2.4,.54,.58,1.7));
const glowCanvas=document.createElement('canvas');
glowCanvas.width=glowCanvas.height=128;
const ctx=glowCanvas.getContext('2d'),fade=ctx.createRadialGradient(64,64,0,64,64,64);
for(const [p,a] of [[0,1],[.1,.7],[.24,.32],[.53,.09],[1,0]])
  fade.addColorStop(p,'rgba(255,255,255,'+a+')');
ctx.fillStyle=fade;ctx.fillRect(0,0,128,128);
const glowMap=new T.CanvasTexture(glowCanvas);
function halo(parent,x,y,z,w,h,color,opacity){
  const glow=new T.Sprite(new T.SpriteMaterial({map:glowMap,color,transparent:true,opacity,
    blending:T.AdditiveBlending,depthWrite:false,toneMapped:false}));
  glow.position.set(x,y,z);glow.scale.set(w,h,1);parent.add(glow);
  return glow;
}
const street=new T.Group();street.visible=false;scene.add(street);
const posts=pack.lamps.map(([x,y,z])=>{
  halo(street,x,y-.11,z,3.6,3.6,0xffb062,.59);
  halo(street,x,y-.09,z,1.4,.44,0xffdf93,.96);
  return V(x,y-.54,z);
});
const lamps=Array.from({length:Math.min(3,posts.length)},()=>{
  const light=new T.PointLight(0xffae67,0,21,2);scene.add(light);return light;
});
const streetGlass=mats[pack.streetLens];
streetGlass.emissive.setHex(0xffcd79);streetGlass.emissiveIntensity=0;
scene.add(sun.target);
dome.material.uniforms.dusk={value:0};
dome.material.fragmentShader='uniform float dusk;\n'+dome.material.fragmentShader.replace('gl_FragColor=vec4(c,1.);',`
  vec3 evening=mix(vec3(.58,.26,.17),vec3(.03,.075,.17),smoothstep(-.07,.24,dir.y));
  evening+=vec3(.87,.41,.17)*pow(glow,13.);
  gl_FragColor=vec4(mix(c,evening,dusk),1.);
`);
const optics=(obj,i)=>{
  const lens=obj.body.children.find(m=>m.material===mats[3]);
  if(lens){
    lens.material=lens.material.clone();
    lens.material.emissive.setHex(0xffeab6);obj.front=lens;
  }
  const g=pack.layout[i];
  obj.glows=[];
  for(const sign of [-1,1]){
    const front=halo(obj.body,sign*g[7]*.01,g[8]*.01,g[6]*.01,1.75,.96,0xffe9c6,0);
    const back=halo(obj.body,sign*g[10]*.01,g[11]*.01,g[9]*.01,1.05,.62,0xff3519,0);
    obj.glows.push({front,back,headAt:front.position.clone(),tailAt:back.position.clone()});
  }
};
fleet.forEach((f,k)=>optics(f,k%5+1));
// Кузов меняет форму и после разрыва креплений. Оторванная деталь
// получает своё поле и движется в мировых осях, без крена и тангажа шасси.
function mountPanels(obj,modelId,source,finish=null){
  obj.panels=Array.from({length:panels.length/(10*16)+1},(_,j)=>{
    const group=model['panel_'+d.cars[modelId].body+'_'+(j+1)].clone();
    const skin=crushMaterial(T,source,finish);
    const lens=group.children.find(m=>m.material===mats[3]);
    skin.attach(group); obj.body.add(group);
    for(const m of group.children)m.material.side=T.DoubleSide;
    if(lens)lens.material.emissive.setHex(0xffeab6);
    return {group,skin,source,lens};
  });
}
function posePanels(obj,slot,heading,stamp,damaged){
  if(!obj.panels)return;
  obj.panels.forEach((p,i)=>{
    const {group,skin,source,lens}=p,off=(panels.length/10)*slot+16*(i<3?i:i-1);
    group.visible=!slot||damaged;
    if(!group.visible)return;
    const frozen=i===3?0:panels[off+14];
    const mode=i===3?0:panels[off];
    if(p.frozen!==frozen || (!frozen&&stamp!==p.stamp) || p.mode!==mode){
      skin.update(damaged&&(!lens||mode<2),frozen?new Float32Array(source.buffer,frozen,source.length):source);
      p.mode=mode;
      p.frozen=frozen;p.stamp=stamp;
    }
    if(i===3)return;
    if(!mode){group.position.set(0,0,0);group.quaternion.identity();return}
    const vec=n=>V().fromArray(panels,off+n);
    group.position.copy(vec(1));
    group.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(vec(4),vec(7),vec(10)));
    if(mode>=2){
      const fix=obj.body.quaternion.clone().invert().multiply(obj.car.quaternion.clone().invert())
        .multiply(new T.Quaternion().setFromAxisAngle(V(0,1,0),-heading));
      group.position.applyQuaternion(fix);group.quaternion.premultiply(fix);
    }
  });
}
// Меняем геометрию только тронутого кузова, сохраняя оптику и посадку руля.
function bendCivil(f,k,serial){
  if((f.serial||0)===serial)return;
  if(!serial||!f.serial){
    const spec=d.cars[k%5+1],key=(serial?'drive_':'')+spec.body;
    const parts=d.assets[key].sections;
    for(const [i,[id]] of d.assets[spec.body].sections.entries()){
      const at=parts.findIndex(([mi])=>mi===id),mesh=f.body.children[i];
      mesh.visible=at>=0;
      if(at>=0)mesh.geometry=model[key].children[at].geometry;
    }
  }
  if(!f.damage){
    const buffers=opponent(k);
    f.damage=crushMaterial(T,buffers.field);
    f.offsets=buffers.wheels;
    f.damage.attach(f.body);
    mountPanels(f,k%5+1,buffers.field);
  }
  f.damage.update(serial>0);
  f.serial=serial;
}
// То же трёхлинейное смещение, что у плафона в p35Band. Сферический
// ореол и источник стоп-сигнала должны уходить внутрь вместе с крылом.
function moveLamp(position,rest,grid){
  position.copy(rest);
  if(!grid)return;
  const x=T.MathUtils.clamp((rest.z+2.25)*31/4.5,0,31);
  const y=T.MathUtils.clamp((1-rest.x)*7.5,0,15);
  const z=T.MathUtils.clamp(rest.y*15/1.7,0,15);
  const a=Math.min(30,Math.floor(x)),b=Math.min(14,Math.floor(y)),c=Math.min(14,Math.floor(z));
  for(let i=0;i<8;i++){
    const offset=4*(a+(i&1)+32*(b+((i>>1)&1)+16*(c+(i>>2))));
    const w=.01*(i&1?x-a:a+1-x)*(i&2?y-b:b+1-y)*(i&4?z-c:c+1-z);
    position.x-=grid[offset+1]*w;
    position.y+=grid[offset+2]*w;
    position.z+=grid[offset]*w;
  }
}
function lightCar(obj,forward,braking){
  const head=night?Math.max(0,forward):0,tail=Math.max(0,-forward);
  if(obj.front)obj.front.material.emissiveIntensity=night?5:0;
  if(obj.brake)obj.brake.material.emissiveIntensity=braking?4:night?.85:0;
  const grid=obj===current ? (effects[1]?field:null) : (obj.serial?obj.panels?.[0].source:null);
  for(const [i,{front,back,headAt,tailAt}] of obj.glows.entries()){
    moveLamp(front.position,headAt,grid);moveLamp(back.position,tailAt,grid);
    const module=obj.panels?.[5-i],lit=!module?.group.visible||!module.mode;
    if(module?.lens)module.lens.material.emissiveIntensity=night&&lit?5:0;
    if(obj===current){
      const beam=lights[1-i],rear=rearSpots[1-i];
      beam.visible=lit;beam.position.copy(front.position);rear.position.copy(back.position);
      beam.target.position.copy(front.position).add(V(i?.98:-.98,-.82,14));
      rear.target.position.copy(back.position).add(V(i?.07:-.07,-.73,-1));
    }
    front.visible=head>0&&lit;front.material.opacity=.82*head;
    back.visible=tail>0&&(night||braking);back.material.opacity=(braking?.76:.29)*tail;
  }
}
const keys=new Set();
let current,index=0,night=false,quiet=false,paused=false,running=false;
let mode=0,angle=.79,pitch=.182,distance=6.75,clock=0,debt=0,until=0;
let viewAngle=angle,viewPitch=pitch,viewDist=distance,yaw=0,dirty=true;
const canvas=renderer.domElement;
const {sin,cos,abs,atan2}=Math;
let wheelCamera=null;
// Лента колёс и пролёты повторяют камеру мастерской из PosadkaOrbit.h.
// Перебор вариантов одной детали не сбрасывает ручной ракурс.
async function changeWheels(axes,focus){
  dirty=true;
  if(focus){
    if(!wheelCamera||wheelCamera.model!==index||wheelCamera.leaving){
      const start=[viewAngle,viewPitch,viewDist,0,.73,0,.5];
      wheelPlan(0,...start);
      wheelCamera={model:index,start,age:0,orbit:0};
    }
    const {axle,slot,close}=focus;
    const key=slot+'/'+axle+'/'+close;
    if(wheelCamera.key!==key){
      const {yaw,pitch,dist,t,duration}=pack.views[slot][axle];
      const point=i=>d.cars[i].wheels[2*axle+1].position;
      const delta=point(index).map((n,k)=>.01*(n-point(0)[k]));
      wheelPlan(close?2:1,sin(wheelCamera.start[0])>0?-yaw:yaw,pitch,dist,
        t[0]+delta[1],t[1]+delta[2],t[2]+delta[0],duration);
      wheelCamera.key=key;
      wheelCamera.orbit=0;
    }
  }else if(wheelCamera&&!wheelCamera.leaving){
    wheelCamera.leaving=true;
    wheelPlan(3,...wheelCamera.start);
  }
  const obj=current;
  if(await rims.apply(obj,...axes.map(a=>Object.values(a).some(Boolean)?a:null))&&obj===current)dirty=true;
}
function inspectWheels(dyaw,dpitch,scale){
  wheelPlan(4,dyaw,dpitch,scale,0,0,0,0);
  wheelCamera.orbit=1.8;
  dirty=true;
}
function wheelFrame(car,target,dt){
  if(!wheelCamera)return false;
  const s=wheelShot(dt,camera.aspect);
  const world=i=>V(-s[i+1],s[i+2],s[i]).multiplyScalar(.01).applyQuaternion(car.quaternion).add(car.position);
  wheelCamera.age+=dt;
  wheelCamera.orbit=Math.max(0,wheelCamera.orbit-dt);
  // На улице и в мастерской оптика отличается. Начало и конец перехода
  // смешиваем с дорожным видом, включая его скоростной угол обзора.
  const blend=T.MathUtils.smoothstep(wheelCamera.age,0,.19)*
    (wheelCamera.leaving?1-T.MathUtils.smoothstep(s[7],.52,1):1);
  camera.position.lerp(world(0),blend);
  target.lerp(world(3),blend);
  const fov=Math.atan(Math.tan(s[6]*Math.PI/360)/camera.aspect)*360/Math.PI;
  camera.fov=T.MathUtils.lerp(camera.fov,fov,blend);
  if(wheelCamera.leaving&&s[7]>=1){wheelCamera=null;return false}
  return s[7]<1||wheelCamera.age<.4||wheelCamera.orbit>0;
}
function view(which,snap=false){
  if(encounter)encounter.manual=true;
  mode=which;
  [angle,pitch,distance]=[[.79,.182,6.75],[Math.PI,.244,6.15],[Math.PI-.84,.094,5.5],[Math.PI,1.09,18]][mode];
  if(snap){viewAngle=angle;viewPitch=pitch;viewDist=distance}
  dirty=true;
}
function dark(value){
  night=value;
  $('dusk').setAttribute('aria-pressed',night);
  dome.material.uniforms.dusk.value=night?1:0;
  hemi.intensity=night?.67:1.16;sun.intensity=night?.87:3.12;
  sun.color.setHex(night?0xff9c61:0xffdfb6);
  scene.environmentIntensity=night?.17:.48;
  scene.fog.color.setHex(night?0x7c686f:0xd8dada);
  renderer.toneMappingExposure=night?.87:1.15;
  for(const lamp of lights)lamp.intensity=night?442:0;
  street.visible=night;streetGlass.emissiveIntensity=night?3.6:0;
  for(const lamp of lamps)lamp.intensity=night?94:0;
  dirty=true;
}
function select(i){
  index=(i+d.cars.length)%d.cars.length;
  if(!choose(index))throw Error('Не удалось включить машину');
  if(current)current.car.visible=false;
  if(!cars.has(index)){
    const obj=build(index,true);
    optics(obj,index);damage.attach(obj.body);cars.set(index,obj);
    mountPanels(obj,index,field,painter.uniforms);
  }
  current=cars.get(index);
  const cfg=d.cars[index],g=pack.layout[index];
  const paint=d.assets['drive_'+cfg.body].sections.find(([id])=>d.rows[id].type==='Paint');
  painter.select(index,d.rows[paint[0]]);
  current.car.visible=true;
  current.body.add(person);
  person.position.set(-g[1]*.01,g[2]*.01,g[0]*.01);
  lights.forEach((beam,i)=>{
    const sign=i?1:-1;
    current.body.add(beam,beam.target);
    beam.position.set(-sign*g[7]*.01,g[8]*.01,g[6]*.01);
    beam.target.position.copy(beam.position).add(V(-sign*.98,-.82,14));
    const rear=rearSpots[i];
    current.body.add(rear,rear.target);
    rear.position.set(-sign*g[10]*.01,g[11]*.01,g[9]*.01);
    rear.target.position.copy(rear.position).add(V(-sign*.07,-.73,-1));
  });
  $('modelName').textContent=cfg.name;
  $('pageNo').textContent='0'+(index+1)+' / 07';
  $('power').textContent=v[29]+' л.с.';
  $('mass').textContent=v[30]+' кг';
  $('axle').textContent=v[31]?'Передний привод':'Задний привод';
  $('edge').hidden=true;
  view(0,true);yaw=-v[3];
  wheelCamera=null;
  shoes.select(index);
  running=testing=false;encounter=null;trial=-1;keys.clear();debt=0;
  sound.stop();
}
function start(){
  if(paused)pause(false);
  if(testing||encounter){testing=false;encounter=null;view(1)}
  if(!running){
    running=true;
    if(mode===0)view(1);
    if(!quiet)sound.unlock();
  }
}
function pause(state){
  paused=state;keys.clear();debt=0;
  $('pauseDrive').querySelector('span').textContent=paused?'Продолжить':'Пауза';
  if(paused)sound.stop();
  else if(running&&!quiet)sound.unlock();
  dirty=true;
}
function reset(){repair();select(index)}
$('pairTest').onclick=()=>{
  reset();
  if(paused)pause(false);
  // До начала плана автомобиль уже проехал две секунды от точки старта.
  // Угол руля и газ передаём в ту же симуляцию, что при езде с клавиатуры.
  for(let j=0;j<10;j++)drive(24,1,0,0);
  encounter={steps:240,slot:-1,hit:0,base:-v[3]};
  running=true;
  if(!quiet)sound.unlock();
  angle=viewAngle=-.83;pitch=viewPitch=.175;distance=viewDist=7.4;
};
$('crashTest').onclick=()=>{
  const next=(trial+1)%trials.length;
  if(!impact(next))return;
  if(paused)pause(false);
  trial=next;testing=running=true;encounter=null;debt=0;keys.clear();
  if(!quiet)sound.unlock();
  mode=0;
  angle=viewAngle=[-.82,-1.15,-2.28,-.89,-1.42][trial];
  pitch=viewPitch=trial===4?.14:.25;distance=viewDist=trial===4?4.95:6.5;
  dirty=true;
};
$('nextModel').onclick=()=>select(index+1);
$('prevModel').onclick=()=>select(index-1);
$('cameraMode').onclick=()=>view((mode+1)%4);
$('dusk').onclick=()=>dark(!night);
$('motorSound').onclick=()=>{
  quiet=!quiet;sound.mute(quiet);
  if(!quiet&&running&&!paused)sound.unlock();
  $('motorSound').textContent=quiet?'Без звука':'Звук';
  $('motorSound').setAttribute('aria-pressed',!quiet);
};
$('pauseDrive').onclick=()=>pause(!paused);
const shortcuts={KeyE:'nextModel',KeyQ:'prevModel',KeyC:'cameraMode',KeyP:'pauseDrive',KeyN:'dusk',KeyX:'crashTest',KeyV:'pairTest'};
window.addEventListener('keydown',e=>{
  if(e.ctrlKey||e.altKey||e.metaKey)return;
  if(shoes.key(e)||painter.key(e)){e.preventDefault();return}
  if(['KeyW','KeyA','KeyS','KeyD','Space'].includes(e.code)){
    e.preventDefault();
    if(!e.repeat){start();keys.add(e.code)}
  }else if(!e.repeat){
    if(shortcuts[e.code])$(shortcuts[e.code]).click();
    if(e.code==='KeyR')reset();
    if(e.code==='KeyH')$('driveHud').hidden=!$('driveHud').hidden;
    if(/^Digit[1-7]$/.test(e.code))select(Number(e.code.at(-1))-1);
  }
});
window.addEventListener('keyup',e=>{
  if(e.code==='Space'){painter.release();shoes.release()}
  keys.delete(e.code);
});
window.addEventListener('blur',()=>{keys.clear();painter.release();shoes.release();if(running)pause(true)});
canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId);
canvas.onpointermove=e=>{
  if(!canvas.hasPointerCapture(e.pointerId))return;
  if(shoes.active)return inspectWheels(-e.movementX*.007,e.movementY*.005,1);
  if(encounter)encounter.manual=true;
  angle-=e.movementX*.007;
  pitch=T.MathUtils.clamp(pitch+e.movementY*.005,.015,1.26);
  dirty=true;
};
canvas.onwheel=e=>{
  e.preventDefault();
  if(shoes.active)return inspectWheels(0,0,Math.exp(e.deltaY*.001));
  if(encounter)encounter.manual=true;
  distance=T.MathUtils.clamp(distance*Math.exp(e.deltaY*.001),3.95,19);dirty=true;
};
window.onresize=()=>{
  renderer.setSize(innerWidth,innerHeight);
  camera.aspect=innerWidth/innerHeight;
  // Изменение буфера очищает и последний кадр на паузе.
  renderDrive(0);
};

// Один пакет на игрока и весь поток. Шлейф идёт против скорости осколка,
// независимо от частоты кадров и замедления времени при ударе.
function makeTrails(){
  const capacity=320,g=new T.BufferGeometry(),indices=[];
  const points=new T.BufferAttribute(new Float32Array(capacity*12),3).setUsage(T.DynamicDrawUsage);
  const data=new T.BufferAttribute(new Float32Array(capacity*12),3).setUsage(T.DynamicDrawUsage);
  const uv=new T.BufferAttribute(new Float32Array(capacity*8),2);
  for(let i=0;i<capacity*4;i+=4){
    indices.push(i,i+1,i+2,i,i+2,i+3);
    uv.setXY(i,-1,0);uv.setXY(i+1,1,0);uv.setXY(i+2,1,1);uv.setXY(i+3,-1,1);
  }
  g.setAttribute('position',points);g.setAttribute('sparkData',data);g.setAttribute('uv',uv);g.setIndex(indices);
  const material=new T.ShaderMaterial({
    blending:T.AdditiveBlending,transparent:true,depthWrite:false,side:T.DoubleSide,forceSinglePass:true,toneMapped:false,
    vertexShader:`
      attribute vec3 sparkData;
      varying vec2 p;
      varying vec3 glow;
      void main(){
        p=uv;glow=sparkData;
        gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);
      }`,
    fragmentShader:`
      varying vec2 p;
      varying vec3 glow;
      void main(){
        float x=p.x, y=(1.-p.y)*glow.z-1.;
        float ramp=smoothstep(0.,1.,p.y);
        float core=x/(.065+.11*ramp);
        float tip=exp2(-13.*(x*x+y*y));
        float ray=exp2(-core*core-24.*min(y,0.)*min(y,0.))*ramp;
        float haze=exp2(-6.*x*x-6.*min(y,0.)*min(y,0.))*ramp;
        vec3 hot=mix(vec3(1.,.22,.025),vec3(1.35,.85,.39),glow.x*ramp);
        vec3 light=ray*hot+haze*vec3(.38,.08,.003)+tip*vec3(.85,.7,.5)*glow.x;
        gl_FragColor=vec4(light,glow.y);
      }`
  });
  const mesh=new T.Mesh(g,material);
  mesh.frustumCulled=false;mesh.visible=false;mesh.renderOrder=3;scene.add(mesh);
  const view=V(),dir=V(),side=V(),tail=V(),axis=V();
  return particles=>{
    let n=0;
    for(let i=0;i<particles.length;i+=8){
      const life=particles[i+6];
      if(!(life>0))continue;
      const head=toLocal(particles[i],particles[i+1],particles[i+2]);
      view.subVectors(camera.position,head);
      const depth=view.length(),heat=particles[i+7];
      if(depth>90||depth<.01)continue;
      view.normalize();
      dir.set(-particles[i+4],particles[i+5],particles[i+3]);
      const speed=dir.length();
      side.crossVectors(view,dir);
      if(side.lengthSq()<1e-8)side.set(1,0,0).applyQuaternion(camera.quaternion);
      if(speed<1e-4)dir.crossVectors(side,view);
      const width=Math.max(.011,depth*.00265)*(.85+.32*heat);
      const length=Math.max(width*2,Math.min(.61,speed*(.021+.013*heat)+.031));
      const light=T.MathUtils.smoothstep(life,0,.09)*(.34+.66*heat)*(.94+.06*Math.sin(74*life+i));
      // Даже летящая прямо в камеру искра сохраняет круглую головку.
      axis.crossVectors(side,view).normalize();
      side.normalize().multiplyScalar(width);dir.normalize();
      const projection=Math.max(0,dir.dot(axis)*length);
      const padding=Math.max(0,width-projection);
      tail.copy(head).addScaledVector(dir,-length).addScaledVector(axis,-padding);
      head.addScaledVector(axis,width);
      for(let k=0;k<4;k++){
        const a=k<2?tail:head,s=k===0||k===3?-1:1;
        points.setXYZ(n,a.x+s*side.x,a.y+s*side.y,a.z+s*side.z);
        data.setXYZ(n++,heat,light,1+(projection+padding)/width);
      }
    }
    mesh.visible=!!n;
    if(!n)return;
    points.needsUpdate=data.needsUpdate=true;
    g.setDrawRange(0,n/4*6);
  };
}
const drawTrails=makeTrails();
function renderDrive(dt){
  const {car,body,wheels,column}=current;
  if(stampField!==effects[0]){
    damage.update(effects[1]!==0);
    stampField=effects[0];
  }
  if(stampAudio!==effects[2]){
    if(!quiet)sound.hit(crash);
    stampAudio=effects[2];
  }
  $('crashTest').disabled=abs(v[8])>.1;
  $('crashTest').setAttribute('aria-pressed',testing);
  $('pairTest').setAttribute('aria-pressed',!!encounter);
  $('roadName').textContent=encounter?(encounter.hit?'Встречный удар · '+d.cars[v[32+16*encounter.slot]].name:'Испытание · Две машины'):
    testing?'Испытание · '+trials[trial]:'улица Энергетиков';
  const forward=v[8],speed=abs(forward);
  car.position.copy(toLocal(v[0],v[1],v[2]));
  car.rotation.set(-v[4],-v[3],v[5],'YXZ');
  const lean=1/Math.sqrt(1+((1.3*abs(v[6])+.72*abs(v[7]))/.03)**2);
  body.rotation.set(-v[6]*lean,0,v[7]*lean);
  posePanels(current,0,v[3],stampField,!!effects[1]);
  const arm=.5*(v[14]+v[15]);
  column.quaternion.setFromAxisAngle(rotation,3.2*arm);
  hands(arm);
  wheels.forEach((w,i)=>{
    const o=4+i*4,[x,y,z]=d.cars[index].wheels[i].position;
    w.rotation.set(v[16+i],(i<2?-v[14+i]:0)-effects[o+3],0,'YXZ');
    w.position.set(-y*.01-effects[o+1],z*.01+v[20+i],x*.01+effects[o]);
  });
  rims.sync(current);
  for(const lamp of rearSpots)lamp.intensity=v[13]?10:night?1.4:0;
  if(night){
    posts.sort((a,b)=>a.distanceToSquared(car.position)-b.distanceToSquared(car.position));
    lamps.forEach((lamp,i)=>lamp.position.copy(posts[i]));
  }
  fleet.forEach((f,k)=>{
    const o=32+16*k;
    f.car.visible=v[o]!==0;
    if(!f.car.visible)return;
    bendCivil(f,k,v[o+11]);
    f.car.position.copy(toLocal(v[o+1],v[o+2],v[o+3]));
    f.car.rotation.set(-v[o+5],-v[o+4],v[o+6],'YXZ');
    posePanels(f,k+1,v[o+4],f.serial,!!f.serial);
    f.wheels.forEach((w,i)=>{
      const [x,y]=d.cars[k%5+1].wheels[i].position;
      const offset=f.serial?f.offsets:null;
      w.position.x=-.01*y-(offset?offset[3*i+1]:0);
      w.position.z=.01*x+(offset?offset[3*i]:0);
      w.rotation.set(v[o+8]*f.r,(i<2?-v[o+7]:0)-(offset?offset[3*i+2]:0),0,'YXZ');
    });
    f.column.quaternion.setFromAxisAngle(rotation,3.2*v[o+7]);
  });
  for(const [m,k,bit] of signals)m.emissiveIntensity=(v[25+k]&bit)?(night?3.2:1.8):0;
  $('speed').textContent=Math.round(3.6*speed);
  $('gear').textContent=v[10]<0?'R':String(v[10]);
  $('turns').textContent=String(Math.round(v[9]/10)*10);
  $('rev').style.width=Math.min(100,v[9]/65)+'%';
  $('rev').style.background=v[9]>5800?'#ff805f':'var(--ice)';
  sun.target.position.copy(car.position);
  sun.position.copy(car.position).add(V(45,night?16:32,-32));
  dome.position.copy(car.position);
  // Боковой план остаётся неподвижным в момент удара. Когда машины
  // расходятся, поднимаемся и открываем место контакта на встречном капоте.
  if(encounter&&!encounter.manual){
    const lead=T.MathUtils.smoothstep(encounter.steps,240,366);
    const end=encounter.hit?T.MathUtils.smoothstep(encounter.steps-encounter.hit,20,164):0;
    angle=-.83-.60*lead-.46*end;
    pitch=.175+.07*lead+.145*end;
    distance=7.4+2.9*lead-.9*end;
  }
  const blend=1-Math.exp(-dt*8.5);
  viewAngle+=atan2(sin(angle-viewAngle),cos(angle-viewAngle))*blend;
  viewPitch+=(pitch-viewPitch)*blend;viewDist+=(distance-viewDist)*blend;
  yaw+=atan2(sin(-v[3]-yaw),cos(-v[3]-yaw))*blend;
  const bearing=viewAngle+(encounter?encounter.base:yaw);
  const target=car.position.clone().add(V(0,.73+Math.min(1,speed*.08)*.32,0));
  if(testing&&!mode&&trial!==4&&trial!==1){
    target.add(V(0,0,trial===2?-.72:.83).applyQuaternion(car.quaternion));
  }
  if(encounter&&encounter.slot>=0){
    const delta=fleet[encounter.slot].car.position.clone().sub(car.position);
    const lead=T.MathUtils.smoothstep(encounter.steps,240,385);
    target.addScaledVector(delta,Math.min(.5,(.8+2.55*lead)/Math.max(1,delta.length())));
  }
  const offset=V(sin(bearing)*cos(viewPitch),sin(viewPitch),cos(bearing)*cos(viewPitch));
  camera.position.copy(target).addScaledVector(offset,viewDist);
  camera.fov=36+Math.min(1,speed*.0218)*6;
  const wheelMoving=wheelFrame(car,target,dt);
  if(painter.active)camera.setViewOffset(innerWidth,innerHeight,-Math.round(innerWidth*.10),0,innerWidth,innerHeight);
  else if(camera.view?.enabled)camera.clearViewOffset();
  else camera.updateProjectionMatrix();
  camera.lookAt(target);
  drawTrails(sparks);
  const eye=V();
  function shine(obj,braking){
    eye.subVectors(camera.position,obj.car.position).normalize();
    const a=obj.car.rotation.y;
    lightCar(obj,eye.x*sin(a)+eye.z*cos(a),braking);
  }
  shine(current,v[13]);
  fleet.forEach((f,k)=>{if(f.car.visible)shine(f,v[32+16*k+9])});
  streetFrame();
  dirty=wheelMoving||abs(sin((angle-viewAngle)*.5))+abs(viewPitch-pitch)+abs(distance-viewDist)>.0001;
}
function advance(now){
  const dt=Math.max(0,Math.min(.1,(now-(clock||now))*.001));clock=now;
  if(running&&!paused&&!painter.active&&!shoes.active){
    const slow=encounter&&(encounter.hit?encounter.steps-encounter.hit<72:encounter.steps>=396);
    debt+=dt*(slow||testing&&effects[3]?30:120);
    const ticks=Math.floor(debt);debt-=ticks;
    if(encounter){
      for(let i=0;i<ticks;i++){
        drive(1,encounter.hit?0:1,encounter.hit?0:-.1,encounter.hit?1:0);
        encounter.steps++;
        if(!encounter.hit){
          let best=1e6;
          for(let k=0;k<fleet.length;k++){
            const o=32+k*16;
            if(!v[o])continue;
            if(v[o+10]){encounter.slot=k;encounter.hit=encounter.steps;break}
            const d2=(v[o+1]-v[0])**2+(v[o+2]-v[1])**2;
            if(d2<best){best=d2;encounter.slot=k}
          }
        }
      }
      if(!encounter.hit&&encounter.steps>520)encounter=null;
    }else drive(ticks,Number(keys.has('KeyW'))-Number(keys.has('KeyS')),Number(keys.has('KeyD'))-Number(keys.has('KeyA')),Number(testing||keys.has('Space')));
    if(v[27]===2){
      select(index);
      $('edge').textContent='Граница участка · Возврат на старт';
      $('edge').hidden=false;until=now+3400;
    }else{
      const far=Math.hypot(v[0]-66.9,v[1]+975.6)>88;
      $('edge').textContent='Конец участка · Развернитесь';
      $('edge').hidden=!far;
      if(!quiet)sound.update(v[9],abs(v[11]),abs(v[8]),v[12],v[10]);
    }
  }else if(now>until)$('edge').hidden=true;
  if(dirty||running&&!paused&&!painter.active&&!shoes.active)renderDrive(dt);
  requestAnimationFrame(advance);
}
select(0);window.onresize();$('loading').hidden=true;
requestAnimationFrame(advance);
