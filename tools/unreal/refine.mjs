// Геометрия, которую в UE изгибает решётка «Сарая». Колёса и ступицы движутся отдельно.
export const deformable = name => name==='saray_base' || /^mod_(?!disc_|caliper_|rims_|tyre_)/.test(name);

// Секция P35M. Позиции в см, индексы локальны для секции. Каждое общее ребро
// делится по собственной длине, поэтому с обеих сторон разбиение одинаковое
// даже на шве материалов, где индексы, нормали и UV могут быть разными.
export function refine(vertices,indices) {
  const limit2=13*13, stride=36;
  let v=vertices, nv=v.length/stride, out=Buffer.allocUnsafe(indices.length), used=0;
  const midpoints=new Map();
  const edge=(i,j)=>{
    const a=i*stride,b=j*stride;
    return [v.readFloatLE(a)-v.readFloatLE(b),v.readFloatLE(a+4)-v.readFloatLE(b+4),
      v.readFloatLE(a+8)-v.readFloatLE(b+8)];
  };
  function grow(buffer) {
    const bigger=Buffer.allocUnsafe(buffer.length*2);
    buffer.copy(bigger);
    return bigger;
  }
  function middle(i,j) {
    if (i>j) [i,j]=[j,i];
    const key=i+':'+j;
    const found=midpoints.get(key);
    if (found!==undefined) return found;
    const a=i*stride,b=j*stride,p=nv*stride;
    if (p===v.length) v=grow(v);
    for (let k=0;k<32;k+=4)
      v.writeFloatLE((v.readFloatLE(a+k)+v.readFloatLE(b+k))*.5,p+k);
    const x=v.readFloatLE(p+12), y=v.readFloatLE(p+16), z=v.readFloatLE(p+20);
    const n=Math.hypot(x,y,z);
    for (let k=12;k<24;k+=4)
      v.writeFloatLE(n>1e-6 ? v.readFloatLE(p+k)/n : v.readFloatLE(a+k),p+k);
    for (let k=32;k<35;k++) v[p+k]=Math.round((v[a+k]+v[b+k])*.5);
    // Альфа обозначает возможность покраски. На стыке вставки с панелью
    // классифицируем новый цвет тем же правилом, что и исходный в Writer.encode.
    const r=v[p+32], g=v[p+33], blue=v[p+34];
    v[p+35]=v[a+35]===v[b+35] ? v[a+35] : (r>=.035*255 && r===g && g===blue ? 255 : 0);
    midpoints.set(key,nv);
    return nv++;
  }
  function triangle(a,b,c) {
    const [x,y,z]=edge(a,b),[u,w,t]=edge(b,c);
    // После записи координат в float32 некоторые узкие грани схлопываются.
    if (x*w===y*u && y*t===z*w && z*u===x*t) return;
    const ab=x*x+y*y+z*z,bc=u*u+w*w+t*t,ca=(x+u)**2+(y+w)**2+(z+t)**2;
    const longest=Math.max(ab,bc,ca);
    if (longest>limit2) {
      // Циклическая перестановка не меняет обход грани.
      if (longest===bc) [a,b,c]=[b,c,a];
      else if (longest===ca) [a,b,c]=[c,a,b];
      const m=middle(a,b);
      triangle(a,m,c);
      triangle(m,b,c);
      return;
    }
    if (used===out.length) out=grow(out);
    used=out.writeUInt32LE(a,used);
    used=out.writeUInt32LE(b,used);
    used=out.writeUInt32LE(c,used);
  }
  for (let i=0;i<indices.length;i+=12)
    triangle(indices.readUInt32LE(i),indices.readUInt32LE(i+4),indices.readUInt32LE(i+8));
  return [v.subarray(0,nv*stride),out.subarray(0,used)];
}
