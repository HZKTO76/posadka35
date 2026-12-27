// Общий загрузчик рига Царёва для портретного просмотра и дороги.
export async function pilot(T,scene,r,unzip,data){
 const tex={};
 await Promise.all(Object.entries(data.images).map(async ([name,base])=>{
  const t=await new T.TextureLoader().loadAsync('data:image/png;base64,'+base);
  if(!name.includes('_'))t.colorSpace=T.SRGBColorSpace;
  t.anisotropy=Math.min(8,r.capabilities.getMaxAnisotropy());tex[name]=t;
 }));
 const body=new T.MeshStandardMaterial({map:tex.body,normalMap:tex.body_n,side:T.DoubleSide});
 const face=new T.MeshPhysicalMaterial({map:tex.face,normalMap:tex.face_n,normalScale:new T.Vector2(1.15,1.15),vertexColors:true});
 face.onBeforeCompile=s=>{
  s.uniforms.skinRG={value:tex.face_r};
  s.vertexShader='varying float scalp;attribute float finish;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nscalp=finish;');
  s.fragmentShader='varying float scalp;uniform sampler2D skinRG;\n'+s.fragmentShader.replace('#include <roughnessmap_fragment>',
     'float roughnessFactor=clamp(texture2D(skinRG,vMapUv).r+.07,.24,.96);')
     .replace('#include <lights_physical_fragment>','#include <lights_physical_fragment>\nmaterial.specularColor*=.82*texture2D(skinRG,vMapUv).g*scalp;');
 };
 const eye=new T.MeshPhysicalMaterial({vertexColors:true,roughness:.115,clearcoat:.8,clearcoatRoughness:.08});
 const hair=new T.MeshPhysicalMaterial({vertexColors:true,roughness:.74,specularIntensity:.34,side:T.DoubleSide});
 const frames=new T.MeshPhysicalMaterial({vertexColors:true,roughness:.18,clearcoat:.77});
 const materials=[body,face,hair,eye,hair,new T.MeshStandardMaterial({vertexColors:true}),frames];
 const bones=Array.from({length:27},()=>new T.Bone()),sk=new T.Skeleton(bones);
 const motion=new Float32Array(await unzip(data.motion));
 const raw=new DataView(await unzip(data.rig));
 let off=0;
 const u=()=>{off+=4;return raw.getUint32(off-4,true)};
 const f=()=>{off+=4;return raw.getFloat32(off-4,true)};
 const bits=()=>raw.getUint8(off++);
 if(u()!==0x48353350||u()!==2||u()!==7)throw Error('Нужен риг Царёва P35H v2');
 off+=24;
 const pieces=[];
 for(const mat of materials){
  const n=u(),ni=u(),changes=u(),g=new T.BufferGeometry();
  const attr=(key,size)=>{
   const a=new Float32Array(n*size);
   g.setAttribute(key,new T.BufferAttribute(a,size));return a;
  };
  const pos=attr('position',3),normal=attr('normal',3),uv=attr('uv',2),color=attr('color',3);
  const joints=attr('skinIndex',4),weights=attr('skinWeight',4),rough=attr('finish',1);
  for(let i=0;i<n;i++){
   for(let j=0;j<3;j++)pos[3*i+j]=f();
   for(let j=0;j<3;j++)normal[3*i+j]=f();
   off+=16;uv[2*i]=f();uv[2*i+1]=1-f();
   for(let j=0;j<3;j++)color[3*i+j]=bits()/255;
   const gloss=bits()/255;rough[i]=mat===body?color[3*i]:gloss;
   for(let j=0;j<4;j++)joints[4*i+j]=bits();
   for(let j=0;j<4;j++)weights[4*i+j]=bits()/255;
  }
  g.setIndex(new T.BufferAttribute(new Uint32Array(raw.buffer,off,ni),1));off+=4*ni;
  if(changes){
   const dp=new Float32Array(3*n),dn=new Float32Array(3*n);
   for(let j=0;j<changes;j++){
    const at=u()*3;for(let c=0;c<3;c++)dp[at+c]=f();for(let c=0;c<3;c++)dn[at+c]=f();
   }
   g.morphTargetsRelative=true;
   g.morphAttributes.position=[new T.BufferAttribute(dp,3)];
   g.morphAttributes.normal=[new T.BufferAttribute(dn,3)];
  }
  if(mat===body){
   body.onBeforeCompile=s=>{
    s.vertexShader='varying float vRough;attribute float finish;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvRough=finish;');
    s.fragmentShader='varying float vRough;\n'+s.fragmentShader.replace('#include <roughnessmap_fragment>','float roughnessFactor=vRough;');
   };
  }
  const mesh=new T.SkinnedMesh(g,mat);mesh.bind(sk,new T.Matrix4());mesh.frustumCulled=false;
  mesh.castShadow=mesh.receiveShadow=true;scene.add(mesh);pieces.push(mesh);
 }
 if(raw.byteLength!==off)throw Error('Длина рига');
 return {bones,pieces,motion};
}
