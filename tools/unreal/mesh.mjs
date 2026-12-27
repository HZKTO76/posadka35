// P35M 1: секции с общей сеткой, цветами и нормалями. Длина и порядок полей проверяются при запекании.
import fs from 'node:fs';
import path from 'node:path';
import { createHash } from 'node:crypto';
import { createCanvas } from '@napi-rs/canvas';
import * as T from 'three';
import { canopy } from './canopy.mjs';
import { TX } from '../../js/mats.js';
import { deformable, refine } from './refine.mjs';
const terrain = {ground:'grs',road:'asph',mark:'asph',dirt:'dirt',cover:'steel'};
export const ue = ([x,y,z]) => [z*100,-x*100,y*100];
const scale = (v, fallback) => Number.isFinite(v) ? Math.round(Math.min(1,Math.max(0,v))*100)/100 : fallback;
const byte = v => Math.max(0, Math.min(255,Math.round(255*v)));
const uints = (...args) => {
  const b = Buffer.alloc(args.length*4);
  args.forEach((v,i)=>b.writeUInt32LE(v,i*4));
  return b;
};
export class Writer {
  constructor(dir, W) {
    this.dir = dir;
    for(const folder of ['meshes','textures']) fs.mkdirSync(path.join(dir,folder),{recursive:true});
    this.names = new Map(Object.entries(W.mats).map(([k,v])=>[v,k]));
    this.paints = new WeakSet();
    this.rims = new WeakMap();
    this.ids = new Map();
    this.images = [new Map(),new Map()];
    this.materials = [];
    this.stats = {};
  }
  // Точный объект car.paint используется оболочкой и сменными панелями.
  // У карбона, оптики и дисков тоже бывает лак, но это другие материалы.
  markPaint(material) {
    if (!material?.isMeshPhysicalMaterial || material.transparent || this.rims.has(material))
      throw Error('Ожидалась непрозрачная эмаль кузова');
    this.paints.add(material);
  }
  // Секции f и l из rimGeo. У штатной штамповки l соответствует
  // крышке ступицы. Фурнитура v, тормоза и шина не входят в эти секции.
  markRim(material, channel) {
    if (!material?.isMeshPhysicalMaterial || material.transparent || this.paints.has(material))
      throw Error('Ожидалось непрозрачное покрытие диска');
    const previous = this.rims.get(material);
    if ((channel !== 'Face' && channel !== 'Lip') || (previous && previous !== channel))
      throw Error('Неверный канал окраски диска ' + channel);
    this.rims.set(material, channel);
  }
  texture(tex, normal) {
    const im = tex?.image;
    if(!im?.width || !im.height || im.width > 8192 || im.height > 8192) return '';
    const cache=this.images[Number(normal)];
    if(cache.has(im))return cache.get(im);
    let c = im;
    if(!c.toBuffer) {
      c = createCanvas(im.width,im.height);
      const ctx=c.getContext('2d');
      if ((im.data instanceof Uint8Array || im.data instanceof Uint8ClampedArray) && im.data.length===im.width*im.height*4) {
        const rgba = ctx.createImageData(im.width,im.height);
        rgba.data.set(im.data);
        if(normal)for(let i=3;i<rgba.data.length;i+=4)rgba.data[i]=255;
        ctx.putImageData(rgba,0,0);
      } else return '';
    }
    const png = c.toBuffer('image/png');
    const key = (normal?'n_':'t_') + createHash('sha256').update(png).digest('hex').slice(0,16);
    fs.writeFileSync(path.join(this.dir,'textures',key+'.png'),png);
    cache.set(im,key);
    return key;
  }
  material(m,meadow=false) {
    const name = this.names.get(m);
    const t = terrain[name];
    const diffuseMap=name==='twig' ? (this.summer ??= canopy()) : t ? TX[t+'c'] : m.map;
    const base = this.texture(diffuseMap,false);
    const normal = this.texture(t ? TX[t+'n'] : m.normalMap,true);
    const opacity = scale(m.opacity,1);
    const type = m.alphaTest>.01 ? 'Cutout' : m.transparent && (opacity<1 || base || name==='water') ? 'Glass':'Surface';
    const val = {type,base,normal,opacity,roughness:scale(m.roughness,.8),metallic:scale(m.metalness,0),
      emission:m.isMeshBasicMaterial ? .25 : m.emissive?.getHex() && !m.emissiveMap ? Math.round(Math.min(4,m.emissiveIntensity)*10)/10 : 0};
    if(name==='road' || name==='dirt') val.roadSurface=name;
    // У штрихов и переходов те же зерно, нормаль и координаты луж, что у дороги.
    if(name==='mark') Object.assign(val,{type:'Surface',opacity:1,roadSurface:'mark'});
    if(name==='lamp') val.streetLens=true;
    if(name==='twig')val.canopy=true;
    if(name==='ground'){
      Object.assign(val,{ground:true,yardBase:this.texture(TX.yardc,false),yardNormal:this.texture(TX.yardn,true),
        mudBase:this.texture(TX.mudc,false),mudNormal:this.texture(TX.mudn,true)});
      if(![val.base,val.normal,val.yardBase,val.yardNormal,val.mudBase,val.mudNormal].every(Boolean))
        throw Error('Не загружены слои почвы');
    }
    if(meadow)val.meadow=true;
    if(name==='cover') { val.metallic=.68; val.roughness=.57; }
    const rim=this.rims.get(m);
    // В P35M сохраняем линейный цвет волокон. Плетение и лак добавляет материал UE.
    if (m.userData?.posadkaCarbon===true) {
      if (!m.isMeshPhysicalMaterial || type!=='Surface' || rim || this.paints.has(m) || base || normal)
        throw Error('Ожидался отдельный материал карбона без карт');
      Object.assign(val,{type:'Carbon',clearCoat:1,clearCoatRoughness:.065});
    } else if (rim || this.paints.has(m)) {
      val.type=rim ? 'Rim'+rim : 'Paint';
      val[rim ? 'rimColor' : 'paintColor']=m.color.toArray().map(v=>T.MathUtils.clamp(v,0,1));
      val.clearCoat=scale(m.clearcoat,1);
      val.clearCoatRoughness=scale(m.clearcoatRoughness,.06);
      if (!rim) val.flakeStrength=scale(m.metalness*.9,.12);
    }
    const key=JSON.stringify(val);
    if(!this.ids.has(key)) {this.ids.set(key,this.materials.length);this.materials.push(val);}
    return this.ids.get(key);
  }
  model(name,root) {
    const list=[];
    root.traverseVisible(o=>{if(o.isMesh)list.push(o);});
    return this.mesh(name,list);
  }
  mesh(name,list,offset=[0,0,0],prototype=false) {
    if(!/^[a-z0-9_]+$/i.test(name)||this.stats[name]) throw Error('Имя меша '+name);
    const sections=new Map();
    for (const o of list) {
      const g=o.geometry;
      if(!g?.attributes.position?.count)continue;
      if(!g.attributes.normal)g.computeVertexNormals();
      const n=g.index?.count??g.attributes.position.count;
      const gs=Array.isArray(o.material)?g.groups:[{start:0,count:n,materialIndex:0}];
      for (const group of gs) {
        const m=Array.isArray(o.material)?o.material[group.materialIndex]:o.material;
        if(!m?.visible || m.opacity<=.001 || !m.colorWrite)continue;
        const start=Math.max(group.start,g.drawRange.start);
        const end=Math.min(n,group.start+group.count,g.drawRange.start+g.drawRange.count);
        if(end-start<3)continue;
        const id=this.material(m,/^tuft_[0-4]$/.test(name));
        if(!sections.has(id))sections.set(id,[]);
        const jobs=sections.get(id);
        const count=(!prototype && o.isInstancedMesh)?o.count:1;
        for(let i=0;i<count;i++) {
          const mat=new T.Matrix4(), tint=new T.Color();
          if(!prototype) {
            mat.copy(o.matrixWorld);
            if(o.isInstancedMesh) {
              const local=new T.Matrix4();o.getMatrixAt(i,local);mat.multiply(local);
              if(o.instanceColor)o.getColorAt(i,tint);
            }
          }
          // У vertMat шероховатость и металличность записаны в атрибут rm.
          // Отводим свободную пару UV только у непрозрачных деталей без карт.
          const row=this.materials[id];
          const surface=(row.type==='Surface' && !row.base && !row.normal && m.vertexColors &&
            m.customProgramCacheKey?.().startsWith('vm')) ? g.attributes.rm : null;
          jobs.push({g,m,mat,tint,start,end,surface});
        }
      }
    }
    const buffers = [], stats={vertices:0,triangles:0,sections:0};
    for(const [id,jobs] of sections){
      const verts=[], faces=[];
      let nv=0,ni=0;
      for(const job of jobs){
        const [v,f]=this.encode(job,offset,nv,this.materials[id].meadow);
        if(!f.length)continue;
        verts.push(v);faces.push(f);
        nv+=v.length/36;ni+=f.length/4;
      }
      if(!ni)continue;
      if (deformable(name)) {
        const [v,f]=refine(Buffer.concat(verts),Buffer.concat(faces));
        if(!f.length)continue;
        nv=v.length/36; ni=f.length/4;
        buffers.push(uints(id,nv,ni),v,f);
      } else buffers.push(uints(id,nv,ni),...verts,...faces);
      stats.vertices+=nv;stats.triangles+=ni/3;stats.sections++;
    }
    if(!stats.sections)return '';
    this.stats[name]=stats;
    fs.writeFileSync(path.join(this.dir,'meshes',name+'.p35'),Buffer.concat([Buffer.from('P35M'),uints(1,stats.sections),...buffers]));
    return name;
  }
  encode({g,m,mat,tint,start,end,surface},offset,base,meadow=false) {
    const {position,normal,uv,color}=g.attributes, ix=g.index;
    const name=this.names.get(m), map=m.map;
    const p=new T.Vector3(), n=new T.Vector3(), st=new T.Vector2();
    const nm=new T.Matrix3().getNormalMatrix(mat);
    const a=new T.Vector3(),b=new T.Vector3(),d=new T.Vector3();
    const paint = this.paints.has(m);
    // У эмали цвет хранится отдельно от затенения, чтобы тёмную машину
    // можно было перекрасить в светлую без деления на исходный цвет.
    const diffuse = paint || this.rims.has(m) ? tint : (m.color||new T.Color()).clone().multiply(tint);
    const c=new T.Color();
    if(map)map.updateMatrix();
    const v=Buffer.allocUnsafe(Math.min(position.count,end-start)*36), f=Buffer.allocUnsafe((end-start)*4);
    const remap=new Int32Array(position.count).fill(-1);
    let nv=0,ni=0;
    const emit=i=>{
      if(remap[i]!==-1)return remap[i];
      p.fromBufferAttribute(position,i).applyMatrix4(mat);
      n.fromBufferAttribute(normal,i).applyMatrix3(nm).normalize();
      if(n.lengthSq()<.2)n.set(0,1,0);
      if(m.side===T.BackSide)n.negate();
      if(uv)st.fromBufferAttribute(uv,i);else st.set(0,0);
      if(map)st.applyMatrix3(map.matrix);
      if(map?.flipY!==false)st.y=1-st.y;
      if(surface)st.set(-12-T.MathUtils.clamp(surface.getX(i),0,1),-12-T.MathUtils.clamp(surface.getY(i),0,1));
      c.copy(diffuse);
      if(m.vertexColors && color)c.fromBufferAttribute(color,i).multiply(diffuse);
      // У рельефа цвет хранит маски слоёв, лампам нужен тёплый оттенок.
      if(name==='lamp') c.multiply(new T.Color(1,.67,.39));
      if(name==='mark') {
        st.set(p.x*.31,1-p.z*.31);
        if(g.attributes.rm?.getY(i)>0) {
          // Здесь RGB — грязь, поперечная координата и возраст полосы.
          const scuff=.42*color.getZ(i)+.28*color.getX(i)+.18;
          c.setRGB(.59,.58,.534).multiplyScalar(1-.29*scuff);
          p.y+=.0015;
        }
      } else if(name==='cover') {
        const u=(g.attributes.rm.getX(i)-.5)*2.2, l=(g.attributes.rm.getY(i)-.5)*2.2;
        st.set(.5+u,.5+l);
        const r=Math.hypot(u,l);
        c.setRGB(.31,.25,.21).multiplyScalar(r>.32 && r<.33 ? .16 : r>.38 ? .44 : .78);
      } else if(name==='bump' && color?.getY(i)>.5) {
        if(Math.floor(st.x)%2)c.setRGB(.65,.385,.018);
        else c.setRGB(.019,.018,.016);
      } else if(name==='ground') {
        // RGB = грязь, лесная тень, песок. Слои смешиваются в M_Ground.
        st.set(p.x*.42,1-p.z*.42);
      } else if(name==='road'||name==='dirt') {
        c.setRGB(.68,.69,.71).multiplyScalar(.95+.05*c.g);
        st.set(p.x*.31,1-p.z*.31);
      }
      if(meadow)st.set(p.x,Math.max(0,p.y));
      const x=100*(p.z-offset[2]),y=100*(offset[0]-p.x),z=100*(p.y-offset[1]);
      if(!Number.isFinite(x+y+z+n.x+n.y+n.z+st.x+st.y+c.r+c.g+c.b))throw Error('Нечисловая вершина '+i+' '+name);
      const off=nv*36;
      v.writeFloatLE(x,off);v.writeFloatLE(y,off+4);v.writeFloatLE(z,off+8);
      v.writeFloatLE(n.z,off+12);v.writeFloatLE(-n.x,off+16);v.writeFloatLE(n.y,off+20);
      v.writeFloatLE(st.x,off+24);v.writeFloatLE(st.y,off+28);
      v[off+32]=byte(c.r);v[off+33]=byte(c.g);v[off+34]=byte(c.b);
      // В shellGeo есть и вставки внутри одной сетки с эмалью.
      // Цвет крыши, уплотнителей и хрома задан в вершинах. У самой
      // эмали и теней на ней одинаковые компоненты RGB.
      const insert=paint && m.vertexColors && color &&
        (color.getX(i)<.035 || color.getX(i)!==color.getY(i) || color.getY(i)!==color.getZ(i));
      // У Surface нулевая альфа означает жёсткую сборку на опорах мотора.
      const motor=g.userData.rigidMotor?.some(([begin,limit])=>i>=begin && i<limit);
      v[off+35]=insert || motor ? 0 : 255;
      return remap[i]=base+nv++;
    };
    // Переход к левосторонней системе UE уже меняет обход. Компенсируем только зеркальные экземпляры.
    const invert=(mat.determinant()<0)!==(m.side===T.BackSide);
    for(let k=start;k+2<end;k+=3) {
      const i=ix?ix.getX(k):k,j=ix?ix.getX(k+1):k+1,l=ix?ix.getX(k+2):k+2;
      // В WebGL шейдер обрезает квадратную подложку люка за чугунным ободом.
      if(name==='cover' && [i,j,l].some(k=>Math.hypot(g.attributes.rm.getX(k)-.5,g.attributes.rm.getY(k)-.5)>.19))continue;
      a.fromBufferAttribute(position,i);b.fromBufferAttribute(position,j);d.fromBufferAttribute(position,l);
      if(b.sub(a).cross(d.sub(a)).lengthSq()<1e-18)continue;
      f.writeUInt32LE(emit(i),ni);f.writeUInt32LE(emit(invert?l:j),ni+4);f.writeUInt32LE(emit(invert?j:l),ni+8);ni+=12;
    }
    return [v.subarray(0,nv*36),f.subarray(0,ni)];
  }
}
