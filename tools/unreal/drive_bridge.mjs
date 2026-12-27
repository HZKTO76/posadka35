// Общая загрузка для стенда в Chromium и теста в Node. Байты P35T, рельеф и ступицы из экспорта UE.
export async function driveBridge(wasm,traffic,height,solid,cars,bodies){
  let heap;
  const env={
    memset:(at,byte,len)=>{heap.fill(byte,at,at+len);return at},
    memcpy:(at,src,len)=>{heap.copyWithin(at,src,src+len);return at},
    memmove:(at,src,len)=>{heap.copyWithin(at,src,src+len);return at},
    lround:x=>Math.sign(x)*Math.round(Math.abs(x)),
    sin:Math.sin,cos:Math.cos,atan:Math.atan,tan:Math.tan,atan2:Math.atan2,
    exp:Math.exp,hypot:Math.hypot,sqrt:Math.sqrt,tanh:Math.tanh,fmod:(a,b)=>a%b,
    remainder:(a,b)=>{
      const q=a/b,n=Math.floor(q);
      return a-b*(q-n===.5?(n%2?n+1:n):Math.round(q));
    },
    _ZNSt3__122__libcpp_verbose_abortEPKcz:()=>{throw Error('Сбой загрузки графа улиц')}
  };
  const {instance:{exports:core}}=await WebAssembly.instantiate(wasm,{env});
  heap=new Uint8Array(core.memory.buffer);
  // Вызов ровно раз. Повторный запуск конструкторов стирает состояние кузовов.
  core.__wasm_call_ctors?.();
  if(height.byteLength!==1025*1025*2||solid.byteLength!==1025*1025||traffic.byteLength>512*1024||cars.length!==7)
    throw Error('Размер данных заезда');
  for(const [i,value] of [height,solid,traffic].entries())
    heap.set(new Uint8Array(value.buffer??value,value.byteOffset??0,value.byteLength),core.buffer(i));
  const hubs=cars.flatMap(car=>car.wheels.flatMap(w=>w.position.slice(0,2).map(c=>c*.01)));
  if(hubs.length!==56||!hubs.every(Number.isFinite))throw Error('Ступицы');
  new Float64Array(heap.buffer,core.buffer(3),56).set(hubs);
  if(!core.loadCity(traffic.byteLength))throw Error('Граф улиц');
  if(bodies.length!==7)throw Error('Семь кузовов');
  for(const [i,grid] of bodies.entries()){
    if(grid.byteLength!==278832)throw Error('Размер решётки '+i);
    heap.set(new Uint8Array(grid.buffer??grid,grid.byteOffset??0,grid.byteLength),core.buffer(7));
    if(!core.loadBody(i))throw Error('Решётка кузова '+i);
  }
  if(!core.choose(0))throw Error('Начальная машина');
  const table=(slot,rows,n)=>Array.from({length:rows},(_,i)=>Array.from(new Float64Array(heap.buffer,core.buffer(slot)+8*n*i,n)));
  function opponent(i){
    if(!Number.isInteger(i)||i<0||i>=9)throw Error('Номер автомобиля');
    const at=core.buffer(11+i);
    return at?{field:new Float32Array(heap.buffer,at,32*1024*4),wheels:new Float64Array(heap.buffer,core.buffer(20+i),12)}:null;
  }
  const wheelShot=(dt,aspect)=>new Float64Array(heap.buffer,core.wheelShot(dt,aspect),8);
  return {choose:core.choose,drive:core.drive,opponent,wheelPlan:core.wheelPlan,wheelShot,values:new Float64Array(heap.buffer,core.buffer(4),32+16*9),
    repair:core.repair,impact:core.impact,effects:new Float64Array(heap.buffer,core.buffer(8),20),
    panels:new Float64Array(heap.buffer,core.buffer(29),10*13*16),
    sparks:new Float64Array(heap.buffer,core.buffer(30),10*32*8),
    field:new Float32Array(heap.buffer,core.buffer(9),32*1024*4),
    crash:new Int16Array(heap.buffer,core.buffer(10),48000),
    layout:table(5,7,16),posts:table(6,4,5)};
}
