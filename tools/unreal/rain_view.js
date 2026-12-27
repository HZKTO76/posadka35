// Мокрый перекрёсток для автономного повтора. Встраивается только для пакета
// с отсчётами Downpour, SprayTrace и звуком RainAudio.
async function makeDownpour(){
 const data=d.shower, seeds=new Float32Array(await unzip(data.seeds)),spray=new DataView(await unzip(data.spray));
 const starts=[];
 for(let k=0,p=0;k<frames.length;k++){starts.push(p);p+=2+12*spray.getUint16(p,true)}
 const rainClock={value:0},active={value:1};
 const audio=new Audio('data:audio/ogg;base64,'+data.rain);
 const play=t=>{
   if(!active.value)return;
   if(audio.paused || Math.abs(audio.currentTime-t)>.14)audio.currentTime=t;
   audio.play().catch(e=>{if(e.name!=='AbortError')$('sound').textContent='Звук недоступен'});
 };
 const pane=new T.WebGLRenderTarget(800,450,{type:T.HalfFloatType,generateMipmaps:true,minFilter:T.LinearMipmapLinearFilter});
 const underside=new T.PerspectiveCamera(),matrix=new T.Matrix4();
 const lamps=data.lamps.filter(p=>Math.hypot(p[0],p[2])<50 && p[1]>5).sort((a,b)=>a[0]**2+a[2]**2-b[0]**2-b[2]**2);
 const matsBelow=new Set(),mirrors=[];
 const spritePad=document.createElement('canvas');spritePad.height=spritePad.width=128;
 const pen=spritePad.getContext('2d'),fall=pen.createRadialGradient(64,64,0,64,64,64);
 for(const [at,color] of [[0,'#fff'],[.07,'#ffffffb5'],[.22,'#ffffff3a'],[.45,'#ffffff16'],[1,'#ffffff00']])fall.addColorStop(at,color);
 pen.fillStyle=fall;pen.fillRect(0,0,128,128);
 const halo=new T.CanvasTexture(spritePad);
 function haze(parent,x,y,z,tint,w,h,intensity){
   const flare=new T.Sprite(new T.SpriteMaterial({map:halo,color:tint,depthWrite:false,opacity:intensity,
       transparent:true,blending:T.AdditiveBlending,fog:true}));
   flare.position.set(x,y,z);flare.scale.set(w,h,1);parent.add(flare);
   return flare;
 }
 const timeNoise=`
 float hashRain(vec2 v){
    vec3 h=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
    h+=dot(h,h.yzx+33.33);
    return fract((h.x+h.y)*h.z);
 }
 float layers(vec2 p){
   vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
   return mix(mix(hashRain(i),hashRain(i+vec2(1,0)),f.x),
     mix(hashRain(i+vec2(0,1)),hashRain(i+vec2(1,1)),f.x),f.y);
 }`;
 function surface(m,row,index){
   if(index===data.streetLens){
     m.emissive.setRGB(10.,4.7,1.65);
   }
   if(row.type==='Glass'){
     m.roughness=.11;
     if(index===2)m.opacity=.52;
     m.color.setRGB(.40,.51,.57);
   }
   if(row.type==='Carbon' || row.type==='Paint'){
     m.roughness=.24;
     if(row.type==='Paint')m.clearcoatRoughness=.14;
   }
   if(row.ground || row.canopy || row.meadow)m.color.setScalar(.66);
   if(['Glass','Paint','Carbon'].includes(row.type)){
     m.customProgramCacheKey=()=> 'rain-film-'+row.type;
     m.onBeforeCompile=s=>{
       Object.assign(s.uniforms,{rainClock,downpour:active});
       s.vertexShader='varying vec3 localPane, paneAxis;\n'+s.vertexShader.replace('#include <begin_vertex>',
        '#include <begin_vertex>\n localPane=position;paneAxis=abs(normal);');
       s.fragmentShader=`varying vec3 localPane, paneAxis;
         uniform float rainClock,downpour;
         ${timeNoise}
       `+s.fragmentShader.replace('#include <normal_fragment_maps>',`
         #include <normal_fragment_maps>
         bool top=paneAxis.y>max(paneAxis.x,paneAxis.z);
         vec2 tile=(top?localPane.xz:(paneAxis.x>paneAxis.z?localPane.zy:localPane.xy))*vec2(103.,top?103.:78.);
         vec2 deriv=fwidth(tile);
         float fade=downpour*(1.-smoothstep(.15,1.05,max(deriv.x,deriv.y)));
         if(fade>.0){
           float h=hashRain(floor(tile));
           float age=fract(h*13.+rainClock*(.16+.17*h));
           vec2 offset=fract(tile)-.5-vec2(h-.5,hashRain(floor(tile)+2.)-.5)*.42;
           if(!top)offset.y+=.24*age*age;
           float wet=smoothstep(.0,.15,age)*(1.-smoothstep(.76,1.,age))*fade*smoothstep(.32,.55,h);
           float r=mix(.08,.215,h);
           vec2 bump=offset/r*(1.-smoothstep(.5*r,r,length(offset)))*wet;
           normal=normalize(normal+vec3(bump*.71,0.));
         }
       `);
     };
   }
   if(!row.roadSurface)return;
   matsBelow.add(m);
   const soil=row.roadSurface==='dirt';
   m.customProgramCacheKey=()=>soil?'wetSoil':'wetRoad';
   m.onBeforeCompile=s=>{
     Object.assign(s.uniforms,{ambience:{value:pane.texture},capture:{value:matrix},rainClock,downpour:active});
     s.vertexShader='varying vec3 asphalt;\n'+s.vertexShader.replace('#include <project_vertex>',
       '#include <project_vertex>\nasphalt=(modelMatrix*vec4(transformed,1.)).xyz;');
     s.fragmentShader=`varying vec3 asphalt;
       uniform mat4 capture;
       uniform sampler2D ambience;
       uniform float rainClock,downpour;
       ${timeNoise}
       vec2 impact(vec2 p){
        vec2 tile=floor(p);
        float h=hashRain(tile);
        float age=fract(rainClock*(.9+.8*h)+h*18.);
        vec2 distanceFrom=fract(p)-.5-.25*vec2(h-.5,hashRain(tile+59.)-.5);
        float r=length(distanceFrom), q=(r-.33*age)*44.;
        float profile=sin(q)*exp(-abs(q)*.53)*(1.-age);
        return profile*distanceFrom/max(.001,r);
       }
     `+s.fragmentShader.replace('#include <roughnessmap_fragment>',`
        vec2 cell=asphalt.xz;
        float cracks=layers(cell*13.)-.5;
        float film=layers(cell*.58)*.53+layers(cell*1.93)*.29+.18*layers(cell*.22)+.068*cracks;
        float pools=smoothstep(.42,.605,film);
        float rainBlend=${soil?'.19':'.84'}*pools;
        diffuseColor.rgb*=mix(.68,.37,pools);
        float roughnessFactor=mix(.51,.083,rainBlend);
     `).replace('#include <opaque_fragment>',`
        vec3 viewer=normalize(cameraPosition-asphalt);
        float incidence=clamp(viewer.y,.015,1.);
        float fres=.038+.76*pow(1.-incidence,4.);
        float scale=abs(dFdx(cell.x))+abs(dFdy(cell.y));
        vec2 ring=vec2(0.);
        if(downpour>.01 && scale<.15){
          ring=(impact(cell*2.)+impact(cell*2.5+21.))*(1.-smoothstep(.026,.15,scale));
        }
        vec2 warp=(normal.xy*.009+cracks*vec2(.002,.005))*(1.-.87*rainBlend)+ring*.037;
        vec4 clip=capture*vec4(asphalt,1.);
        vec2 reflected=clip.xy/max(clip.w,.01)*.5+.5+warp;
        vec2 edge=smoothstep(vec2(0.),vec2(.035),min(reflected,1.-reflected));
        float blur=4.1-3.8*rainBlend;
        vec3 seen=textureLod(ambience,reflected,blur).rgb;
        float coat=edge.x*edge.y*smoothstep(.05,.25,clip.w)*(.24+rainBlend)*fres;
        outgoingLight=mix(outgoingLight,seen,clamp(coat,0.,.85));
        outgoingLight+=vec3(.054,.07,.11)*abs(ring.x+ring.y)*rainBlend;
        #include <opaque_fragment>
     `);
   };
 }
 function street(){
   renderer.toneMappingExposure=1.28;
   scene.fog.color.setHex(0x627a9e);scene.fog.density=.016;
   scene.background.setHex(0x7788a4);
   scene.traverse(o=>{if(o.isHemisphereLight){o.color.setHex(0xc8deff);o.groundColor.setHex(0x4d5b75);o.intensity=.69}});
   sun.color.setHex(0x99b7ea);sun.intensity=.3;sun.castShadow=false;
   dome.material.fragmentShader=dome.material.fragmentShader.replace('gl_FragColor=vec4(c,1.);',`
     vec3 cloudy=mix(vec3(.142,.195,.29),vec3(.025,.05,.096),pow(max(.0,dir.y),.53));
     gl_FragColor=vec4(cloudy+vec3(.047,.011,.01)*pow(glow,7.),1.);`);
   for(const lamp of lamps){
     const [x,y,z]=lamp;
     haze(scene,x,y-.07,z,0xffb058,4.2,4.2,.6);
     haze(scene,x,y-.05,z,0xffd584,1.8,.31,.96);
     if(Math.hypot(x,z)<30){
       const light=new T.PointLight(0xffae65,78,20,2);
       light.position.set(x,y-.55,z);scene.add(light);
     }
   }
   // Список нужен для исключения самой поверхности из зеркального прохода.
   scene.traverse(m=>{if(m.isMesh && matsBelow.has(m.material))mirrors.push(m)});
 }
 const cars=[];
 function optics(car,index){
   const head=car.children.find(m=>m.material===mats[3]);
   if(head){
     head.material=head.material.clone();
     head.material.emissive.setRGB(5.2,4.5,3.2);
   }
   const f=index===0?2.15:2.02;
   const glows=[];
   for(const side of [-1,1]){
     glows.push(haze(car,side*.61,.61,f,0xffe8bc,1.8,1.02,.60));
     glows.push(haze(car,side*.67,.64,-f,0xff3817,.99,.61,.44));
   }
   cars.push({car,glows});
 }
 const cones=[];
 function stage(views,main,traffic){
   views[0]=[[-27.85,1.42,-2.58],[-17.4,.82,1.05],45];
   views[1]=[[-6.75,1.21,6.32],[1.85,.83,-.57],44];
   views[2]=[[-15,10.8,15.5],[1,0,-1],51];
   document.querySelector('small').textContent='Посадка 35   /   Харовск     ·     20:40';
   document.querySelector('h1').textContent='Ливень на Энергетиков';
   document.querySelector('footer .line span').textContent='C++  /  WebGL     ·     J   Переключить дождь';
   $('bar').value='4.75';
   for(let k=0;k<4;k++){
     const light=new T.SpotLight(0xffe4bc,96,22,.45,.76,1.6);
     scene.add(light,light.target);cones.push(light);
   }
 }
 // Буфер содержит реальные положения центров брызг, а полоса ориентируется
 // поперёк луча камеры в вершинном шейдере. В трейсе оси UE, здесь Three.
 const count=8192, geometry=new T.InstancedBufferGeometry();
 geometry.copy(new T.PlaneGeometry(2,2));
 const points=new T.InstancedBufferAttribute(new Float32Array(count*3),3);
 const speed=new T.InstancedBufferAttribute(new Float32Array(count*3),3);
 const tint=new T.InstancedBufferAttribute(new Float32Array(count*3),3);
 for(const [name,attribute] of Object.entries({center:points,velocity:speed,profile:tint})){
   attribute.setUsage(T.DynamicDrawUsage);geometry.setAttribute(name,attribute);
 }
 const lightPos=Array.from({length:4},()=>V()),lightDir=lightPos.map(()=>V());
 const sheet=new T.Mesh(geometry,new T.ShaderMaterial({
   transparent:true,depthWrite:false,side:T.DoubleSide,
   uniforms:{sources:{value:lightPos},axes:{value:lightDir},bulbs:{value:lamps.slice(0,4).map(p=>V(...p))}},
   vertexShader:`
     attribute vec3 center,velocity,profile;
     uniform vec3 sources[4],axes[4],bulbs[4];
     varying vec2 offset;
     varying vec4 pigment;
     varying float kind;
     void main(){
       vec3 ray=center-cameraPosition;
       float r=length(ray);ray/=max(.01,r);
       kind=profile.z;
       bool cloud=abs(kind-1.)<.5;
       vec3 u=normalize(cross(cloud?vec3(0.,1.,0.):velocity,ray));
       vec3 v=cross(ray,u);
       float travel=abs(dot(v,velocity));
       float stretch=cloud?.55*profile.x:kind>1.5?min(.019,.00075*travel):min(.21,.0045*travel);
       float width=max(profile.x,.00075*r);
       vec3 tip=center+u*position.x*width+v*position.y*(width+stretch);
       float brightness=0.;
       for(int i=0;i<4;i++){
         vec3 d=center-sources[i];float t=dot(d,axes[i]);
         float a=max(0.,1.-length(d-t*axes[i])/(.22+.43*max(0.,t)));
         if(t>0.)brightness+=a*a*8./(1.+.07*dot(d,d));
         d=center-bulbs[i];
         brightness+=max(0.,1.-length(d.xz)/6.)*8./(1.+.03*dot(d,d));
       }
       vec3 rgb=vec3(.58,.76,1.)+vec3(1.,.61,.24)*brightness;
       float alpha=profile.y*min(1.,profile.x/width)*smoothstep(.3,1.,r);
       pigment=vec4(rgb,alpha);
       offset=position.xy;
       gl_Position=projectionMatrix*viewMatrix*vec4(tip,1.);
     }`,
   fragmentShader:`
     varying vec2 offset;
     varying vec4 pigment;
     varying float kind;
     void main(){
       float d=max(0.,1.-dot(offset,offset));
       vec2 p=abs(offset);
       float mask=kind<.5?(1.-smoothstep(.08,1.,p.x/max(.05,1.-.88*p.y)))*(1.-smoothstep(.32,1.,p.y)):
         kind<1.5?d*d*d:smoothstep(.02,.54,d);
       gl_FragColor=vec4(pigment.rgb,pigment.a*mask);
       #include <tonemapping_fragment>
       #include <colorspace_fragment>
     }`
 }));
 sheet.frustumCulled=false;sheet.renderOrder=6;scene.add(sheet);
 const wrap=(p,w)=>p-w*Math.floor(p/w+.5);
 function particles(t,index,dir){
   const eye=camera.position;
   let n=0;
   const p=starts[index], end=p+2+12*spray.getUint16(p,true);
   for(let i=p+2;i<end && n<count;i+=12){
     const v=j=>spray.getInt16(i+j,true)*.01;
     points.setXYZ(n,-v(2),v(4),v(0));
     speed.setXYZ(n,-spray.getInt8(i+7)*.2,spray.getInt8(i+8)*.2,spray.getInt8(i+6)*.2);
     const mask=spray.getUint8(i+11);
     tint.setXYZ(n,spray.getUint8(i+9)*(mask===1?.0018:.001),1.4*spray.getUint8(i+10)/255,mask);n++;
   }
   const east=.64*Math.sin(t*.87),west=.37*Math.sin(t*1.17);
   const gustX=.5568*Math.cos(t*.87),gustY=.4329*Math.cos(t*1.17);
   if(active.value)for(let i=0;i<seeds.length && n<count;i+=9){
     const s=seeds[i+6]*.01;
     const dx=wrap(-(seeds[i+1]+t*seeds[i+4])*.01-west-975.6-eye.x,s);
     const dz=wrap((seeds[i]+t*seeds[i+3])*.01+east-66.9-eye.z,s);
     const dy=wrap((seeds[i+2]+t*seeds[i+5])*.01+4-eye.y,s);
     if(dy+eye.y<.085 || dx*dir.x+dy*dir.y+dz*dir.z<.2)continue;
     const r=Math.sqrt(dx*dx+dy*dy+dz*dz)/s;
     if(r>=.5)continue;
     const tone=seeds[i+7],fade=Math.min(1,(.5-r)/.16)*Math.min(1,(1-seeds[i+8])/.115);
     points.setXYZ(n,eye.x+dx,eye.y+dy,eye.z+dz);
     speed.setXYZ(n,-seeds[i+4]*.01-gustY,seeds[i+5]*.01,seeds[i+3]*.01+gustX);
     tint.setXYZ(n,(s>20?.0085:.0050)*tone,fade*(.29+.36*tone),0);n++;
   }
   points.needsUpdate=speed.needsUpdate=tint.needsUpdate=true;geometry.instanceCount=n;
 }
 function update(t,index){
   rainClock.value=t;
   const dir=camera.getWorldDirection(V());
   const closest=[];
   for(const item of cars){
     if(!item.car.visible)continue;
     const facing=item.car.getWorldDirection(V()),toCam=camera.position.clone().sub(item.car.position);
     item.glows.forEach((flare,j)=>flare.visible=(j%2?-1:1)*toCam.dot(facing)>0);
     closest.push([item.car,facing,toCam.lengthSq()]);
   }
   closest.sort((a,b)=>a[2]-b[2]);
   cones.forEach((spot,k)=>{
     const slot=closest[k];spot.visible=!!slot;
     lightPos[k].set(0,-90,0);lightDir[k].set(0,-1,0);
     if(!slot)return;
     const [car,axis]=slot;
     spot.intensity=60.+52.*T.MathUtils.smoothstep(slot[2],36,185);
     spot.position.copy(car.position).addScaledVector(axis,2.11);spot.position.y+=.61;
     spot.target.position.copy(spot.position).addScaledVector(axis,9);spot.target.position.y-=.95;
     lightPos[k].copy(spot.position);lightDir[k].subVectors(spot.target.position,spot.position).normalize();
   });
   particles(t,index,dir);
   const planeY=.13+.0067*camera.position.x+.006*camera.position.z;
   const normal=V(-.0067,1,-.006).normalize();
   underside.position.copy(camera.position).addScaledVector(normal,-2*(camera.position.y-planeY)*normal.y);
   underside.up.set(0,-1,0);
   underside.lookAt(underside.position.clone().add(dir.reflect(normal)));
   underside.projectionMatrix.copy(camera.projectionMatrix);
   underside.updateMatrixWorld();matrix.multiplyMatrices(underside.projectionMatrix,underside.matrixWorldInverse);
   sheet.visible=false;
   for(const mesh of mirrors)mesh.visible=false;
   renderer.setRenderTarget(pane);renderer.render(scene,underside);renderer.setRenderTarget(null);
   for(const mesh of mirrors)mesh.visible=true;
   sheet.visible=true;
 }
 return {surface,street,optics,stage,update,audio,play,
   seek(t){audio.currentTime=t},pause(){audio.pause()},
   get enabled(){return !!active.value},
   toggle(t,playing){
     active.value=1-active.value;
     document.querySelector('h1').textContent=active.value?'Ливень на Энергетиков':'После дождя';
     if(!active.value)audio.pause();else if(playing)play(t);
   }};
}
