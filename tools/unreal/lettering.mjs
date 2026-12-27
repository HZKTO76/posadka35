// Тот же P35L, что читает PosadkaType.h в игре. Распаковываем только нужные глифы.
export function loadType(buffer){
  const src=new Uint8Array(buffer),view=new DataView(buffer);
  let cursor=0;
  function read(bytes=2,signed=false){
    const pos=cursor;cursor+=bytes;
    return bytes===4?view.getUint32(pos,true):signed?view.getInt16(pos,true):view.getUint16(pos,true);
  }
  if(read(4)!==0x4c353350||read(4)!==1||read(4)!==6)throw Error('Неверная библиотека шрифтов');
  const count=read(4);
  const faces=Array.from({length:6},()=>{
    const n=read(),glyphs=new Map(),kerning=new Map();
    for(let i=0;i<count;i++){
      const code=read(),left=read(2,true),top=read(2,true),w=read(),h=read(),step=read(),bytes=read(4);
      glyphs.set(code,{left,top,w,h,step,start:cursor,end:cursor+bytes});
      cursor+=bytes;
    }
    for(let i=0;i<n;i++)kerning.set(read()*65536+read(),read(2,true));
    return {glyphs,kerning};
  });
  if(cursor!==src.length)throw Error('Ошибка размера P35L');
  function mask(g){
    if(g.alpha)return g.alpha;
    const a=new Uint8Array(g.w*g.h);
    let p=0;
    for(let i=g.start;i<g.end;){
      const b=src[i++],n=b<128?b+1:b<192?b-127:b-191;
      if(b>=192){a.set(src.subarray(i,i+n),p);i+=n}
      else if(b>=128)a.fill(255,p,p+n);
      p+=n;
    }
    if(p!==a.length)throw Error('Ошибка глифа');
    return g.alpha=a;
  }
  function layout(text,face){
    if(!text||text.length>18||!faces[face])return;
    const {glyphs,kerning}=faces[face],runs=[];
    let x=0,prev=0,l=Infinity,t=Infinity,r=-Infinity,b=-Infinity;
    for(const c of text){
      const code=c.codePointAt(0),g=glyphs.get(code);
      if(!g)return;
      x+=kerning.get(prev*65536+code)??0;
      if(g.w){
        const u=x+g.left;
        runs.push({x:u,g});
        l=Math.min(l,u);t=Math.min(t,g.top);r=Math.max(r,u+g.w);b=Math.max(b,g.top+g.h);
      }
      x+=g.step;prev=code;
    }
    if(runs.length)return {runs,l,t,w:r-l,h:b-t,aspect:(r-l)/(b-t)};
  }
  // Как в PosadkaType::Scale. Уменьшая, считаем покрытие по всей ширине пикселя.
  function resample(src,n,m,stride){
    const out=new Uint8Array(src.length/n*m),step=n*16/(15*m),size=Math.max(1,step);
    for(let j=0;j<m;j++){
      const mid=(j+.5-m/32)*step;
      if(mid<0||mid>=n)continue;
      const start=mid-.5*size,end=mid+.5*size,lo=Math.max(0,Math.trunc(start));
      for(let row=0;row<src.length;row+=n*stride)for(let a=0;a<stride;a++){
        let sum=0;
        for(let i=lo;i<n&&i<end;i++)
          sum+=src[row+a+i*stride]*(Math.min(end,i+1)-Math.max(start,i));
        out[(row/n)*m+a+j*stride]=Math.round(sum/size);
      }
    }
    return out;
  }
  function raster(shape,W,H){
    const pixels=new Uint8Array(shape.w*shape.h);
    for(const {x,g} of shape.runs){
      const a=mask(g);
      for(let y=0;y<g.h;y++){
        const row=(y+g.top-shape.t)*shape.w+x-shape.l;
        for(let i=0;i<g.w;i++){
          const v=a[y*g.w+i];
          pixels[row+i]=v+Math.floor(((255-v)*pixels[row+i]+127)/255);
        }
      }
    }
    return resample(resample(pixels,shape.w,W,1),shape.h,H,W);
  }
  return {layout,raster};
}
