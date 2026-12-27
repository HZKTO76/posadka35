// Единственный источник образцов у стенда и редактора в UE — PosadkaLacquer.h.
export function readLacquer(source){
  const colors=Array.from(source.matchAll(/\{\s*"([^"]+)"\s*,\s*0x([\da-f]{6})\s*\}/gi),m=>[m[1],parseInt(m[2],16)]);
  const coats=Array.from(source.matchAll(/\{\s*"([^"]+)"\s*,\s*\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}\s*\}/g),
    m=>[m[1],...m.slice(2,5).map(Number)]);
  if(colors.length!==36||coats.length!==6||coats.some(c=>c.slice(1).some(v=>v>100)))
    throw Error('Неверная палитра PosadkaLacquer.h');
  return {colors,coats};
}

// Встраивается целиком в автономный файл. Меняются только uniform-параметры
// активного игрока, даже если у машин в потоке такая же геометрия.
export function drivePainter(T,{colors,coats},$,redraw,modal){
  const panel=$('paintPanel'),hud=$('driveHud'),open=$('openPaint');
  const saved=new Map(),tint=new T.Vector4(),finish=new T.Vector4(),effects=new T.Vector2();
  const uniforms={p35Tint:{value:tint},p35Finish:{value:finish},p35Effects:{value:effects}};
  let stock,model,active=false,comparing=false,group=0;
  let original,draft;
  const hex=n=>'#'+n.toString(16).padStart(6,'0').toUpperCase();
  function button(parent,name,action){
    const b=document.createElement('button');
    b.title=name;b.setAttribute('aria-label',name);b.onclick=action;parent.append(b);
    return b;
  }
  const swatches=colors.map(([name,rgb],i)=>{
    const b=button($('paintSwatches'),name+'  '+hex(rgb),()=>pick(0,i));
    b.style.setProperty('--chip',hex(rgb));return b;
  });
  const finishes=coats.map(([name],i)=>{
    const b=button($('paintFinishes'),name,()=>pick(1,i));
    b.textContent=name;return b;
  });
  function show(){
    const [color,surface]=comparing?original:draft;
    const base=color<0?new T.Color(...stock.paintColor):new T.Color(colors[color][1]);
    tint.set(base.r,base.g,base.b,color<0?0:1);
    if(surface<0){
      finish.set(stock.roughness,stock.metallic,stock.clearCoat,stock.clearCoatRoughness);
      effects.set(stock.flakeStrength,0);
    }else{
      const [,m,s,c]=coats[surface],metal=m/100,matte=1-s/100;
      const smooth=(a,b,v)=>T.MathUtils.smoothstep(v,a,b);
      finish.set(.05+.85*matte,metal,c/100,.04+.54*smooth(.20,.97,matte));
      const falloff=x=>smooth(0,1,1-Math.abs(x));
      effects.set(Math.min(1,metal*(1-smooth(.75,1,metal))*1.18),falloff((m-45)/22)*falloff((s-78)/30)*c/100);
    }
    redraw();
    if(!active)return;
    const code=hex(base.getHex());
    panel.style.setProperty('--color',code);
    $('paintTitle').textContent=color<0?'Заводской':colors[color][0];
    $('paintHex').textContent=code;
    $('paintMode').textContent=comparing?'До изменений':'Эмаль кузова';
    $('paintCompare').setAttribute('aria-pressed',comparing);
    $('paintFactory').setAttribute('aria-pressed',color<0&&surface<0);
    $('paintCoatName').textContent=surface<0?'Заводское':coats[surface][0];
    for(const [k,list] of [swatches,finishes].entries()){
      const index=k?surface:color;
      list.forEach((b,i)=>b.setAttribute('aria-pressed',i===index));
    }
    panel.dataset.focus=group?'coat':'color';
  }
  function select(i,row){
    if(!row?.paintColor)throw Error('Не найден материал эмали машины '+i);
    model=i;stock=row;comparing=false;
    original=saved.get(i)||[-1,-1];draft=original.slice();
    $('paintFactory').style.setProperty('--chip',hex(new T.Color(...stock.paintColor).getHex()));
    show();
  }
  function toggle(accept=false){
    if(active&&accept&&!comparing){original=draft.slice();saved.set(model,original)}
    comparing=false;draft=original.slice();group=0;
    active=!active;panel.hidden=!active;
    hud.classList.toggle('painting',active);
    open.setAttribute('aria-expanded',active);
    if(active)hud.hidden=false;
    modal(active);
    show();
  }
  function pick(k,i){
    if(!active||comparing)return;
    group=k;draft[k]=i;show();
  }
  function compare(held){
    if(!active||held===comparing)return;
    comparing=held;show();
  }
  function reset(){
    if(!active||comparing)return;
    draft=[-1,-1];group=0;show();
  }
  function key(e){
    if(e.code==='KeyB'){
      if(!e.repeat)toggle();
      return true;
    }
    if(!active)return false;
    if(['KeyQ','KeyE','KeyC','KeyN'].includes(e.code)||/^Digit[1-7]$/.test(e.code))return false;
    if(e.code==='Space')compare(true);
    else if(e.code==='Backspace'||e.code==='Escape'){if(!e.repeat)toggle()}
    else if(!comparing){
      const step={ArrowLeft:-1,ArrowRight:1,ArrowUp:group?-3:-6,ArrowDown:group?3:6}[e.code];
      if(step){
        const n=group?coats.length:colors.length;
        pick(group,draft[group]<0?(step>0?0:n-1):(draft[group]+step+n)%n);
      }else if(!e.repeat){
        if(e.code==='Enter'||e.code==='NumpadEnter')toggle(true);
        if(e.code==='Delete')reset();
        if(e.code==='Tab'){group=1-group;show()}
      }
    }
    return true;
  }
  open.onclick=()=>toggle();
  $('paintAccept').onclick=()=>{if(!comparing)toggle(true)};
  $('paintCancel').onclick=()=>toggle();
  $('paintFactory').onclick=reset;
  const hold=$('paintCompare');
  hold.onpointerdown=e=>{
    if(e.button!==0)return;
    hold.setPointerCapture(e.pointerId);compare(true);
  };
  hold.onpointerup=hold.onpointercancel=hold.onlostpointercapture=()=>compare(false);
  return {uniforms,select,key,release:()=>compare(false),get active(){return active}};
}
