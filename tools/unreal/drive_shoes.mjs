// Весь редактор встраивается через toString(). Принятые колёса, примерка
// и снимок для рендера независимы даже при одновременной правке двух осей.
export function driveShoes({catalog,$,change,modal}){
  const slots=['rims','rimSize','rimFace','rimLip','tyre','disc','caliper'];
  const names=['Модель диска','Диаметр','Спицы','Обод','Шины','Тормозной диск','Суппорт'];
  const hud=$('driveHud'),panel=$('wheelPanel'),open=$('openWheels'),compare=$('wheelCompare');
  const axes=[$('wheelBoth'),$('wheelFront'),$('wheelRear')];
  const saved=new Map();
  const stock=()=>Object.fromEntries(slots.map(slot=>[slot,0]));
  const copy=pair=>pair.map(axis=>({...axis}));
  const slot=()=>slots[row];
  // 0 — обе оси, 1 — передняя, 2 — задняя.
  const target=i=>axis===0||axis===i+1;
  let model=0,row=0,axis=0,close=false,active=false;
  let original=[stock(),stock()],draft=copy(original);
  let held=false,pointer=null;
  const comparing=()=>held||pointer!==null;
  function label(part,id){
    if(id==='rims'&&part.rims===0&&slots.some(key=>part[key]!==0))return 'Диск с отверстиями';
    return catalog[id][part[id]].name;
  }
  const rows=slots.map((id,i)=>{
    const b=document.createElement('button'),part=document.createElement('span'),item=document.createElement('b');
    b.dataset.slot=id;part.textContent=names[i];b.append(part,item);
    b.onclick=()=>stepTo(i);
    $('wheelParts').append(b);
    return {b,item};
  });
  // Набор клавиш не пересоздаём при смене оттенка, чтобы не терять указатель.
  let strip='';
  function options(id,index,mixed){
    const list=$('wheelOptions'),items=catalog[id];
    if(strip!==id){
      strip=id;
      list.replaceChildren();
      list.classList.toggle('swatches',items.some(item=>item.color));
      for(const [i,item] of items.entries()){
        const b=document.createElement('button');
        if(item.color)b.style.setProperty('--chip','#'+item.color);
        b.onclick=()=>choose(i);
        list.append(b);
      }
    }
    for(const [i,item] of items.entries()){
      const b=list.children[i];
      const title=id==='rims'&&i===0?'Заводские, с другими деталями — диск с отверстиями':item.name;
      b.setAttribute('aria-label',title);
      b.title=title;
      b.setAttribute('aria-pressed',!mixed&&index===i);
    }
  }
  function show(){
    const preview=comparing()?original:draft;
    const axle=axis===2?1:0;
    const focus=active?{axle,close,slot:slot()}:null;
    change(copy(preview),focus);
    if(!active)return;
    axes.forEach((b,i)=>b.setAttribute('aria-pressed',axis===i));
    $('wheelMode').textContent=comparing()?'До изменений':'Колёса';
    $('wheelZoom').setAttribute('aria-pressed',close);
    $('wheelZoomText').textContent=close?'Общий план':'Крупный план';
    compare.setAttribute('aria-pressed',comparing());
    $('wheelFactory').title='Вернуть заводские колёса '+['на обеих осях','спереди','сзади'][axis]+' (Delete)';
    for(const [i,id] of slots.entries()){
      const {b,item}=rows[i];
      const index=preview[axle][id];
      const front=label(preview[0],id),rear=label(preview[1],id);
      const mixed=!axis&&front!==rear;
      const value=mixed?'Разные':axle?rear:front;
      const color=!mixed&&catalog[id][index].color;
      item.textContent=value;
      item.classList.toggle('hasColor',!!color);
      if(color)item.style.setProperty('--chip','#'+color);
      b.title=mixed?'Спереди — '+front+' · Сзади — '+rear:value;
      b.setAttribute('aria-pressed',i===row);
      b.classList.toggle('changed',preview.some((part,k)=>target(k)&&part[id]!==original[k][id]));
      if(i!==row)continue;
      $('wheelName').textContent=value;
      $('wheelName').title=b.title;
      const num=n=>String(n).padStart(2,'0');
      $('wheelCount').textContent=(mixed?'—':num(index+1))+' / '+num(catalog[id].length);
      $('wheelPart').textContent=names[i];
      options(id,index,mixed);
    }
  }
  function select(i){
    model=i;held=false;pointer=null;
    original=saved.get(i)||[stock(),stock()];
    draft=copy(original);
    show();
  }
  function toggle(accept=false){
    if(!active&&hud.classList.contains('painting'))return;
    if(active&&accept){
      if(comparing())return;
      original=copy(draft);
      saved.set(model,original);
    }
    draft=copy(original);held=false;pointer=null;
    active=!active;
    if(active){hud.hidden=false;row=0;axis=0;close=false}
    hud.classList.toggle('wheeling',active);
    open.setAttribute('aria-expanded',active);
    panel.hidden=!active;
    modal(active);
    show();
  }
  function stepTo(i){
    if(!active||comparing())return;
    row=(i+slots.length)%slots.length;show();
  }
  function axleTo(i){
    if(!active||comparing())return;
    axis=i;show();
  }
  function choose(index){
    if(!active||comparing())return;
    draft.forEach((part,i)=>{if(target(i))part[slot()]=index});
    show();
  }
  function cycle(dir){
    const n=catalog[slot()].length;
    choose((draft[axis===2?1:0][slot()]+dir+n)%n);
  }
  function reset(){
    if(!active||comparing())return;
    draft=draft.map((part,i)=>target(i)?stock():part);
    show();
  }
  function zoom(){
    if(!active||comparing())return;
    close=!close;show();
  }
  function release(){
    if(!comparing())return;
    held=false;pointer=null;
    if(active)show();
  }
  function key(e){
    if(e.code==='KeyK'){
      if(!e.repeat)toggle();
      return true;
    }
    if(!active)return false;
    if(['KeyQ','KeyE','KeyN'].includes(e.code)||/^Digit[1-7]$/.test(e.code))return false;
    if(e.code==='Escape'||e.code==='Backspace'){
      if(!e.repeat)toggle();
    }else if(e.code==='Space'){
      if(!e.repeat&&!held){held=true;show()}
    }else if(!comparing()){
      if(e.code==='ArrowUp')stepTo(row-1);
      else if(e.code==='ArrowDown')stepTo(row+1);
      else if(e.code==='ArrowLeft')cycle(-1);
      else if(e.code==='ArrowRight')cycle(1);
      else if(!e.repeat){
        if(e.code==='Tab')axleTo((axis+(e.shiftKey?2:1))%3);
        if(e.code==='Delete')reset();
        if(e.code==='KeyI')zoom();
        if(e.code==='Enter'||e.code==='NumpadEnter')toggle(true);
      }
    }
    return true;
  }
  open.onclick=()=>toggle();
  axes.forEach((b,i)=>b.onclick=()=>axleTo(i));
  $('wheelPrev').onclick=()=>cycle(-1);
  $('wheelNext').onclick=()=>cycle(1);
  $('wheelFactory').onclick=reset;
  $('wheelZoom').onclick=zoom;
  $('wheelAccept').onclick=()=>toggle(true);
  $('wheelCancel').onclick=()=>toggle();
  compare.onpointerdown=e=>{
    if(!active||e.button!==0||pointer!==null)return;
    compare.setPointerCapture(e.pointerId);pointer=e.pointerId;show();
  };
  compare.onpointerup=compare.onpointercancel=compare.onlostpointercapture=e=>{
    if(e.pointerId!==pointer)return;
    pointer=null;if(active&&!held)show();
  };
  return {select,key,release,get active(){return active}};
}
