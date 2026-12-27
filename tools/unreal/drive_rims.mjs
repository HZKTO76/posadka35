// Колёса для автономного заезда. Секции из P35M передаются отдельно, поэтому
// одинаковый протектор и крепёж разных комплектов достаточно распаковать один раз.
export function packRims(custom,read,zip){
  const rows=JSON.parse(read('materials.json'));
  const models={},materials={},images={},chunks=[],seen=new Map(),slots={};
  function pack(name){
    if(models[name])return name;
    const b=read('meshes/'+name+'.p35');
    if(b.toString('ascii',0,4)!=='P35M'||b.readUInt32LE(4)!==1)throw Error(name);
    const sections=models[name]=[];
    let p=12;
    for(let j=0;j<b.readUInt32LE(8);j++){
      const id=b.readUInt32LE(p),n=b.readUInt32LE(p+4),k=b.readUInt32LE(p+8);
      const {type,base,rimColor}=rows[id];
      materials[id]={type,base,rimColor};
      if(base&&!images[base])images[base]='data:image/png;base64,'+read('textures/'+base+'.png').toString('base64');
      p+=12;
      const idx=p+36*n;
      if(n>65535||k%3)throw Error('Индексы '+name);
      let flat=n===k;
      for(let i=0;i<k&&flat;i++)flat=b.readUInt32LE(idx+4*i)===i;
      // Отдельные массивы по компонентам лучше сжимаются при повторе спиц.
      // Положение с шагом 0,01 мм, UV без квантования для надписей на шинах.
      const end=n*(base?23:15);
      const raw=Buffer.alloc(end+(flat?0:k*2));
      for(let i=0;i<n;i++,p+=36){
        for(let a=0;a<3;a++){
          const v=p+4*((a+1)%3),sign=a===0?-1:1;
          raw.writeInt16LE(Math.round(b.readFloatLE(v)*sign*1000),2*(n*a+i));
          raw.writeInt16LE(Math.round(b.readFloatLE(v+12)*sign*32767),2*(n*(3+a)+i));
          raw[n*(12+a)+i]=b[p+32+a];
        }
        if(base){
          raw.writeFloatLE(b.readFloatLE(p+24),15*n+4*i);
          raw.writeFloatLE(1-b.readFloatLE(p+28),19*n+4*i);
        }
      }
      if(!flat)for(let i=0;i<k;i++){
        const value=b.readUInt32LE(p+4*i);
        if(value>=n)throw Error('Вершина '+name);
        raw.writeUInt16LE(value,end+2*i);
      }
      p+=k*4;
      const bytes=zip(raw);
      if(!seen.has(bytes)){
        seen.set(bytes,chunks.length);
        chunks.push(bytes);
      }
      sections.push([id,n,flat?0:k,seen.get(bytes)]);
    }
    if(p!==b.length||!sections.length)throw Error('Секции '+name);
    return name;
  }
  for(const id of ['rims','tyre','disc','caliper','rimSize','rimFace','rimLip']){
    const slot=[...custom.slots,...custom.wheelMenu].find(s=>s.id===id);
    const spin=id==='rims'||id==='tyre';
    slots[id]=slot.options.map(({name,brand,description,price,color,bySize})=>{
      const item={name,brand,description,price};
      if(color)item.color=color.replace(/^#/,'');
      // Правые обод и шина получены поворотом левых на 180° вокруг Y.
      // Тормоза справа и слева разные, их положение уже запечено в P35M.
      if(bySize)item.bySize=bySize.map(([l,r,l2,r2])=>{
        if(l!==l2||r!==r2)throw Error('Различаются оси '+name);
        return spin?[pack(l)]:[pack(l),pack(r)];
      });
      return item;
    });
  }
  return {slots,sizes:custom.sizes,hubOffsets:custom.hubOffsets,models,materials,images,chunks};
}

// Встраивается через toString(). Размер кэшей ограничен исходным каталогом.
// Точки крепления — те же четыре группы, которые анимирует renderDrive.
export function rimLibrary(T,pack,unzip,mats){
  const {slots,models,materials,images,chunks,hubOffsets}=pack;
  const vehicles=new WeakMap(),shapes=new Map(),paints=new Map(),textures=new Map();
  const loader=new T.TextureLoader();
  function geometry([id,n,k,chunk]){
    const mapped=!!materials[id].base;
    const key=[chunk,n,k,mapped].join('/');
    if(!shapes.has(key))shapes.set(key,(async()=>{
      const raw=new DataView(await unzip(chunks[chunk]));
      const pos=new Float32Array(n*3),normal=new Int16Array(n*3),rgb=new Uint8Array(n*3);
      const uv=mapped?new Float32Array(n*2):null;
      for(let i=0;i<n;i++){
        for(let a=0;a<3;a++){
          pos[i*3+a]=raw.getInt16(2*(n*a+i),true)*.00001;
          normal[i*3+a]=raw.getInt16(2*(n*(3+a)+i),true);
          rgb[i*3+a]=raw.getUint8(n*(12+a)+i);
        }
        if(uv){
          uv[2*i]=raw.getFloat32(15*n+4*i,true);
          uv[2*i+1]=raw.getFloat32(19*n+4*i,true);
        }
      }
      const g=new T.BufferGeometry();
      g.setAttribute('position',new T.BufferAttribute(pos,3));
      g.setAttribute('normal',new T.BufferAttribute(normal,3,true));
      g.setAttribute('color',new T.BufferAttribute(rgb,3,true));
      if(uv)g.setAttribute('uv',new T.BufferAttribute(uv,2));
      if(k){
        const idx=new Uint16Array(k),offset=n*(mapped?23:15);
        for(let i=0;i<k;i++)idx[i]=raw.getUint16(offset+2*i,true);
        g.setIndex(new T.BufferAttribute(idx,1));
      }
      return g;
    })());
    return shapes.get(key);
  }
  function material(id,setup){
    const {type,base,rimColor}=materials[id];
    const slot=type==='RimFace'?'rimFace':type==='RimLip'?'rimLip':null;
    const shade=slot?setup[slot]:0;
    if(!slot&&!base)return mats[id];
    const key=id+'/'+shade;
    if(!paints.has(key))paints.set(key,(async()=>{
      const m=mats[id].clone();
      if(slot){
        m.side=T.DoubleSide; // В rimGeo плоскости спиц имеют обе лицевые стороны.
        if(shade)m.color.setHex(parseInt(slots[slot][shade].color,16));
        else m.color.fromArray(rimColor);
      }
      if(base){
        if(!textures.has(base))textures.set(base,loader.loadAsync(images[base]).then(t=>{
          t.wrapS=t.wrapT=T.RepeatWrapping;
          t.anisotropy=8;t.colorSpace=T.SRGBColorSpace;
          return t;
        }));
        m.map=await textures.get(base);
      }
      return m;
    })());
    return paints.get(key);
  }
  async function part(id,setup,right){
    const spin=id==='rims'||id==='tyre';
    const name=slots[id][setup[id]].bySize[setup.rimSize][right&&!spin?1:0];
    const group=new T.Group();
    group.name=id;
    if(right&&spin)group.rotation.y=Math.PI;
    const meshes=await Promise.all(models[name].map(async section=>{
      const [g,m]=await Promise.all([geometry(section),material(section[0],setup)]);
      const mesh=new T.Mesh(g,m);
      mesh.castShadow=mesh.receiveShadow=true;
      return mesh;
    }));
    return group.add(...meshes);
  }
  async function wheel(setup,right){
    const [rim,tyre,disc,caliper]=await Promise.all(
      ['rims','tyre','disc','caliper'].map(id=>part(id,setup,right)));
    const hub=new T.Group();
    hub.name='hub';
    const shift=hubOffsets.find(h=>Object.entries(h.when).every(([k,v])=>setup[k]===v));
    hub.position.x=(right?-1:1)*(shift?.offset??0);
    hub.add(disc,caliper);
    return {hub,parts:[rim,tyre,hub]};
  }
  function sync(obj){
    const state=vehicles.get(obj);
    if(!state)return;
    // YXZ в renderDrive: компенсируем спин, сохраняя поворот руля и смятие.
    for(let i=0;i<4;i++)if(state.hubs[i])state.hubs[i].rotation.x=-obj.wheels[i].rotation.x;
  }
  async function apply(obj,front,rear=front){
    let state=vehicles.get(obj);
    if(!state){
      state={stock:obj.wheels.map(w=>w.children.slice()),hubs:[],keys:[null,null],ticket:0};
      vehicles.set(obj,state);
    }
    const ticket=++state.ticket;
    const axes=[front,rear].map(input=>{
      if(input==null)return null;
      const setup={};
      for(const [key,list] of Object.entries(slots)){
        const v=input[key]??0;
        if(!Number.isInteger(v)||!list[v])throw RangeError('Недоступный вариант '+key);
        setup[key]=v;
      }
      return setup;
    });
    const keys=axes.map(a=>a&&Object.values(a).join('/'));
    const next=await Promise.all(obj.wheels.map((_,i)=>{
      const axle=i>>1;
      if(keys[axle]===state.keys[axle])return null;
      return axes[axle]?wheel(axes[axle],i%2):{hub:null,parts:state.stock[i]};
    }));
    // При быстром перелистывании или отмене старые загрузки не меняют выбор.
    if(ticket!==state.ticket)return false;
    next.forEach((entry,i)=>{
      if(!entry)return;
      const w=obj.wheels[i];
      w.clear().add(...entry.parts);
      state.hubs[i]=entry.hub;
    });
    state.keys=keys;
    sync(obj);
    return true;
  }
  return {apply,sync};
}
