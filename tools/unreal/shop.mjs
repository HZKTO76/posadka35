// Автономная примерочная. Прайс берём из того же экспорта, что в PosadkaShop.h.
// Счёт живёт только во вкладке. Нативный клиент хранит его вместе с гаражом.
export class ShowroomShop {
  constructor(budget,slots){
    this.cash=budget;
    this.owned=new Set();
    this.slots=slots;
  }
  quote(id,index,item){
    const kit=id==='kit',wheel=id==='rimf'||id==='rimr';
    const changes=kit?item.parts:{[wheel?'rims':id]:index};
    const parts=[];
    let total=0,due=0;
    for(const [section,number] of Object.entries(changes)){
      if(!number)continue;
      const key=section+'#'+number,price=this.slots[section].options[number].price;
      if(!Number.isSafeInteger(price)||price<=0)throw Error('Нет цены '+key);
      total+=price;
      if(!this.owned.has(key)){parts.push(key);due+=price}
    }
    const cost=kit&&due?Math.min(due,Math.max(50,Math.round(item.price*due/(50*total))*50)):due;
    return {title:item.name,cost,discount:due-cost,parts,balance:this.cash};
  }
  service(title,cost){
    return {title,cost,discount:0,parts:[],balance:this.cash};
  }
  pay(q){
    if(!q||!Number.isSafeInteger(q.cost)||q.cost<0||q.cost>this.cash||q.balance!==this.cash||
      q.parts.some(p=>this.owned.has(p)))return false;
    this.cash-=q.cost;
    for(const p of q.parts)this.owned.add(p);
    return true;
  }
}

// Диалог занимает место левой карточки, не заслоняя выбранную деталь.
export function bindCheckout($,shop,beep){
  const dialog=$('order'),yes=$('buy'),no=$('return'),tag=$('wallet');
  const money=value=>value.toLocaleString('ru-RU')+' ₽';
  let item=null,fitting=false;
  function balance(){
    tag.hidden=!shop;
    if(shop)$('balance').textContent=money(shop.cash);
  }
  balance();
  function clear(){
    item=null;
    if(dialog.open)dialog.close();
    document.body.classList.remove('paying');
  }
  function reject(){
    if(!item||fitting)return;
    const revert=item.cancel;
    clear();beep();revert();
  }
  function install(){
    if(!item||fitting||!shop.pay(item.quote))return;
    const order=item;
    clear();
    order.apply();
    balance();
    fitting=true;
    $('progressText').textContent=order.quote.title;
    $('fitting').hidden=false;
    document.body.classList.add('fitting');
    setTimeout(()=>{
      $('fitting').hidden=true;
      document.body.classList.remove('fitting');
      fitting=false;
      order.finish();
    },480);
  }
  function open(quote,apply,cancel=()=>{},finish=()=>{}){
    if(item||fitting)return;
    item={quote,apply,cancel,finish};
    if(quote.cost===0){install();return}
    const enough=quote.cost<=shop.cash;
    $('orderTitle').textContent=enough?'Купить и установить?':'Недостаточно средств';
    $('orderPart').textContent=quote.title;
    $('funds').textContent=money(shop.cash);
    $('rates').hidden=$('saving').hidden=!quote.discount;
    $('fullPrice').textContent=money(quote.cost+quote.discount);
    $('discount').textContent='−'+money(quote.discount);
    $('charge').textContent=money(quote.cost);
    $('difference').textContent=enough?'Останется':'Не хватает';
    $('after').textContent=money(Math.abs(shop.cash-quote.cost));
    dialog.classList.toggle('missing',!enough);
    yes.disabled=!enough;
    no.textContent=enough?'Нет':'К деталям';
    document.body.classList.add('paying');
    dialog.showModal();
    (enough?yes:no).focus({preventScroll:true});
    beep();
  }
  yes.onclick=install;no.onclick=reject;
  for(const b of [yes,no])b.onpointermove=e=>{
    if(e.pointerType==='mouse'&&(e.movementX||e.movementY)&&!b.disabled)b.focus({preventScroll:true});
  };
  dialog.oncancel=e=>{e.preventDefault();reject()};
  dialog.onclick=e=>{
    const r=dialog.getBoundingClientRect();
    if(e.target===dialog&&(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))reject();
  };
  window.addEventListener('keydown',e=>{
    if(!item&&!fitting)return;
    e.preventDefault();e.stopImmediatePropagation();
    if(fitting||e.repeat)return;
    if(e.code==='Escape'||e.code==='Backspace')reject();
    else if(['Tab','ArrowUp','ArrowDown','ArrowRight','ArrowLeft'].includes(e.code)){
      (document.activeElement===yes||yes.disabled?no:yes).focus({preventScroll:true});beep();
    }else if(['Enter','NumpadEnter','Space'].includes(e.code)){
      if(document.activeElement===yes&&!yes.disabled)install();else reject();
    }
  },true);
  return {open,money};
}
