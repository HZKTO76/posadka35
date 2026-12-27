// Самостоятельная примерочная ПК. Те же шкалы и параметры лака, что в PosadkaLacquer.h.
import {paints,coatings,hex,hsv} from '../../js/painteditor.js';

export function pearlStrength(surface){
  if(!surface)return 0;
  const falloff=x=>{
    const t=Math.max(0,1-Math.abs(x));
    return t*t*(3-2*t);
  };
  return falloff((surface[0]-45)/22)*falloff((surface[1]-78)/30)*Math.max(0,Math.min(1,surface[2]/100));
}

export function enamelParameters(surface){
  const [metal,smooth,clear]=surface.map(v=>Math.max(0,Math.min(100,v))/100);
  const step=(a,b,v)=>{
    const t=Math.max(0,Math.min(1,(v-a)/(b-a)));
    return t*t*(3-2*t);
  };
  const matte=1-smooth;
  return [.05+.85*matte,metal,clear,.04+.54*step(.20,.97,matte),Math.min(1,metal*(1-step(.75,1,metal))*1.18)];
}

export function rimParameters(surface,lip,stamped){
  const params=enamelParameters(surface).slice(0,4);
  if(stamped){
    const fade=x=>{
      const t=Math.max(0,Math.min(1,x));
      return t*t*(3-2*t);
    };
    const bare=.056+.729*Math.pow(1-Math.max(0,Math.min(100,surface[1]))/100,lip?.67:.48);
    const weight=fade((params[1]-.7)/.25)*(1-fade(params[2]/.35));
    params[0]+=(bare-params[0])*weight;
  }
  return params;
}

export function paintCost(pages){
  let price=pages[0].dirty?500:0;
  for(let i=1;i<=2;i++)price+=pages[i].dirty?150:pages[i+2].dirty?100:0;
  return price;
}

export class BodyMix{
  constructor(base,original){
    this.base=base;
    this.original=original;
    this.reset();
  }
  reset(){
    this.initial=hsv(this.original.tone??this.base.tone);
    this.factory=hsv(this.base.tone);
    this.draft={...this.original};
    this.levels=[0,0,0,...(this.original.surface??this.base.surface)];
    this.load(this.initial);
  }
  load(values){
    this.anchor=values;
    this.current=[...values];
    values.forEach((v,i)=>this.levels[i]=Math.round((i?100:360)*v));
  }
  get tone(){return this.draft.tone??this.base.tone}
  copyFrom(source){
    this.load(hsv(source.tone));
    this.tint(source.tone);
    this.levels.splice(3,3,...source.levels.slice(3));
    this.changeSurface();
  }
  get dirty(){
    return this.draft.tone!==this.original.tone || String(this.draft.surface)!==String(this.original.surface);
  }
  sample(i){
    const tone=paints[i][1];
    if(this.tone===tone)return;
    this.load(hsv(tone));
    this.tint(tone);
  }
  tint(tone){
    this.draft.tone=tone===this.original.tone?this.original.tone:tone===this.base.tone?null:tone;
  }
  coat(i){
    const [,metal,matte,clear]=coatings[i];
    this.levels.splice(3,3,...[metal,1-matte,clear].map(v=>Math.round(v*100)));
    this.changeSurface();
  }
  changeSurface(){
    const s=this.levels.slice(3);
    this.draft.surface=String(s)===String(this.original.surface)?this.original.surface:
      String(s)===String(this.base.surface)?null:s;
  }
  adjust(i,value){
    const scale=i?100:360;
    value=Math.max(0,Math.min(scale,Math.round(value)));
    if(this.levels[i]===value)return;
    this.levels[i]=value;
    if(i>=3){this.changeSurface();return}
    const same=(v,j)=>[0,j?0:360].includes(Math.abs(this.levels[j]-Math.round(v*(j?100:360))));
    const source=[this.initial,this.factory,this.anchor].find(c=>c.every(same));
    if(source)this.current=[...source];
    else this.current[i]=same(this.anchor[i],i)?this.anchor[i]:same(this.initial[i],i)?this.initial[i]:value/scale;
    this.tint(hex(this.current));
  }
}

// Редактор хранит черновик до Enter. Во время оплаты ввод принимает только окно заказа.
export function bindEnamel($,shop,checkout,beep,preview,leave){
  const film=$('paintSheet'),tools=$('paintBar'),samples=$('pigments'),coats=$('coatings');
  const names=['Оттенок','Насыщенность','Яркость','Металлик','Гладкость','Лак'];
  const sliders=[],buttons=[];
  const zones=$('mixZones'),tabs=Array.from(zones.querySelectorAll('button'));
  let edit=null,pages=[],zone=0,palette=false,focus=0,compare=false;
  function select(i){
    if(!edit||compare||zone===i)return;
    zone=i;
    edit=pages[i];
    focus=palette?Math.max(0,paints.findIndex(([,c])=>c===edit.tone)):0;
    beep();draw();
  }
  tabs.forEach((tab,i)=>tab.onclick=()=>select(i));
  $('mixBody').onclick=()=>{
    if(!zone||!edit||compare)return;
    edit.copyFrom(pages[0]);beep();draw();
  };
  $('mixAxle').onclick=()=>{
    if(!zone||!edit||compare)return;
    pages[zone<=2?zone+2:zone-2].copyFrom(edit);beep();draw();
  };
  function button(text,action){
    const b=document.createElement('button');
    b.textContent=text;
    b.onclick=action;
    buttons.push(b);return b;
  }
  function choose(i){
    if(!edit||compare)return;
    focus=i;
    if(i<36)edit.sample(i);else edit.coat(i-36);
    beep();draw();
  }
  paints.forEach(([name,tone],i)=>{
    const b=button('',()=>choose(i));
    b.title=name+' · '+tone.toUpperCase();
    b.setAttribute('aria-label',name);
    b.style.setProperty('--tone',tone);
    samples.append(b);
  });
  coatings.forEach(([name,m,r,c],i)=>{
    const b=button(name,()=>choose(36+i));
    b.style.setProperty('--spread',Math.round(5+40*r)+'%');
    b.style.setProperty('--shine',.17+.73*c);
    coats.append(b);
  });
  names.forEach((name,i)=>{
    const row=document.createElement('label'),number=document.createElement('strong'),range=document.createElement('input');
    range.type='range';range.min=0;range.max=i?100:360;range.step=1;
    range.id='level'+i;range.setAttribute('aria-label',name);
    range.oninput=()=>{if(edit&&!compare){focus=i;edit.adjust(i,Number(range.value));draw()}};
    range.onpointerdown=()=>{if(edit&&!compare){focus=i;draw(false)}};
    row.append(name,number,range);$('mixSliders').append(row);
    sliders.push({row,number,range});
  });
  function draw(render=true){
    const color=edit.tone,v=edit.levels;
    const sample=paints.findIndex(([,tone])=>tone===color);
    const coat=coatings.findIndex(([,m,r,c])=>[m,1-r,c].every((n,k)=>Math.round(100*n)===v[k+3]));
    $('toneName').textContent=sample<0?'Свой цвет':paints[sample][0];
    $('toneCode').textContent=color.toUpperCase();
    $('layerName').textContent=coat<0?(edit.draft.surface?'Своё покрытие':edit.base.name):coatings[coat][0];
    $('beforeColor').style.background=edit.original.tone??edit.base.tone;
    film.style.setProperty('--color',color);
    $('mixSliders').hidden=palette;$('mixGrid').hidden=!palette;
    $('mixPalette').setAttribute('aria-pressed',palette);
    $('mixValues').setAttribute('aria-pressed',!palette);
    buttons.forEach((b,i)=>{
      b.setAttribute('aria-pressed',i===sample||coat>=0&&i===36+coat);
      b.classList.toggle('aimed',focus===i);
    });
    sliders.forEach(({row,range,number},i)=>{
      row.classList.toggle('aimed',focus===i);
      range.value=v[i];number.textContent=v[i]+(i?'%':'°');
      range.style.setProperty('--pos',v[i]/range.max*100+'%');
    });
    sliders[1].range.style.background='linear-gradient(90deg,white,'+hex([v[0]/360,1,1])+')';
    sliders[2].range.style.background='linear-gradient(90deg,#02080b,'+hex([v[0]/360,v[1]/100,1])+')';
    tabs.forEach((tab,i)=>{
      tab.setAttribute('aria-pressed',i===zone);
      tab.style.setProperty('--tone',pages[i].tone);
      tab.classList.toggle('changed',pages[i].dirty);
    });
    zones.hidden=compare;
    $('mixBody').hidden=$('mixAxle').hidden=!zone||compare;
    $('otherAxle').textContent=zone<=2?'На заднюю ось':'На переднюю ось';
    const cost=paintCost(pages);
    $('mixCost').textContent=cost&&shop?checkout.money(cost):'';
    $('mixAction').textContent=!cost?'Готово':shop?'Купить':'Нанести';
    $('mixCompare').setAttribute('aria-pressed',compare);
    $('mixOriginal').hidden=!compare;
    film.inert=compare;
    film.classList.toggle('comparing',compare);
    if(render)preview(pages.map(p=>compare?p.original:p.draft),zone);
  }
  function toggle(grid){
    if(!edit||compare||grid===palette)return;
    palette=grid;
    focus=grid?Math.max(0,paints.findIndex(([,c])=>c===edit.tone)):0;
    beep();draw(false);
  }
  function close(commit){
    const mix=pages.map(p=>commit?p.draft:p.original);
    edit=null;
    film.hidden=tools.hidden=zones.hidden=true;
    document.body.classList.remove('mixing');
    leave(mix);beep(commit);
  }
  function apply(){
    if(!edit||compare)return;
    const cost=paintCost(pages);
    if(!shop||!cost){close(true);return}
    const name=pages.slice(1).some(p=>p.dirty)
      ?(pages[0].dirty?'Окраска кузова и дисков':'Окраска дисков')
      :$('toneName').textContent+' · '+$('layerName').textContent;
    checkout.open(shop.service(name,cost),()=>{},()=>draw(),()=>close(true));
  }
  function showOriginal(state){
    if(!edit||compare===state)return;
    compare=state;draw();
  }
  function move(dx,dy,step){
    if(palette){
      const row=focus<36?Math.floor(focus/6):6+Math.floor((focus-36)/2);
      const next=row+dy,w=row<6?6:2,n=next<6?6:2;
      const col=Math.floor(((focus%w)+.5)*n/w)+dx;
      if(next>=0&&next<9&&col>=0&&col<n)choose(next<6?6*next+col:36+2*(next-6)+col);
    }else if(dy){
      focus=(focus+6+dy)%6;beep();draw(false);
    }else{edit.adjust(focus,edit.levels[focus]+dx*step);draw()}
  }
  $('mixPalette').onclick=()=>toggle(true);
  $('mixValues').onclick=()=>toggle(false);
  $('mixReset').onclick=()=>{if(edit&&!compare){edit.reset();beep();draw()}};
  $('mixBack').onclick=()=>{if(edit&&!compare)close(false)};
  $('mixApply').onclick=apply;
  $('mixCompare').onpointerdown=e=>{
    if(e.button===0){e.currentTarget.setPointerCapture(e.pointerId);showOriginal(true)}
  };
  $('mixCompare').onlostpointercapture=()=>showOriginal(false);
  window.addEventListener('blur',()=>showOriginal(false));
  window.addEventListener('keyup',e=>{if(e.code==='Space')showOriginal(false)});
  window.addEventListener('keydown',e=>{
    if(!edit||e.ctrlKey||e.metaKey||e.altKey)return;
    e.stopImmediatePropagation();e.preventDefault();
    if(e.code==='Space'){showOriginal(true);return}
    if(compare)return;
    const dir=['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].indexOf(e.code);
    if(dir>=0){move([-1,1,0,0][dir],[0,0,-1,1][dir],e.shiftKey?5:1);return}
    if(e.repeat)return;
    if(e.code==='KeyQ'||e.code==='KeyE')select((zone+(e.code==='KeyQ'?4:1))%5);
    if(e.code==='KeyB')$('mixBody').click();
    if(e.code==='KeyZ')$('mixAxle').click();
    if(e.code==='Tab')toggle(!palette);
    if(e.code==='Delete')$('mixReset').click();
    if(e.code==='Enter'||e.code==='NumpadEnter')apply();
    if(e.code==='Escape'||e.code==='Backspace')close(false);
  },true);
  return function open(bases,custom){
    pages=bases.map((base,i)=>new BodyMix(base,custom[i]));
    zone=0;edit=pages[zone];
    focus=0;palette=compare=false;
    film.hidden=tools.hidden=false;
    document.body.classList.add('mixing');beep();draw();
  };
}
