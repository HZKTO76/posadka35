// Функция целиком встраивается в автономный тест-драйв. Банк Motor::Names, моно PCM16, 48 кГц.
export function createEngine(clips) {
  const bands = [850, 1500, 2300, 3300, 4500, 6000];
  const halfPi = Math.PI / 2;
  const clamp = (x, a, b) => Number.isFinite(x) ? Math.max(a, Math.min(b, x)) : a;
  let audio = null, muted = false;

  function init(ctx) {
    const master = ctx.createGain();
    master.gain.value = 0;
    master.connect(ctx.destination);
    const motor = ctx.createBiquadFilter();
    motor.type = 'lowpass';
    motor.frequency.value = 2150;
    motor.Q.value = -3;
    motor.connect(master);

    function buffer(name) {
      const pcm = clips[name];
      if (!pcm?.length) throw Error('Нет записи двигателя ' + name);
      const wave = ctx.createBuffer(1, pcm.length, 48000);
      const data = wave.getChannelData(0);
      for (let i = 0; i < pcm.length; ++i) data[i] = pcm[i] / 32768;
      return wave;
    }

    // Та же полоса шума трения, что в Motor::Voice::Effects. Первый проход
    // прогревает фильтры и сводит конец петли с началом второго прохода.
    const scrub = ctx.createBuffer(1, 48000, 48000);
    const samples = scrub.getChannelData(0);
    let slow = 0, body = 0;
    for (let pass = 0; pass < 2; ++pass) {
      let seed = 35;
      for (let i = 0; i < samples.length; ++i) {
        seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
        const noise = (seed >>> 8) / 8388608 - 1;
        slow += .11 * (noise - slow);
        body += .029 * (noise - body);
        samples[i] = (slow - body) * (2900 / 32768);
      }
    }

    const loops = [];
    function loop(wave, output, rate = 1) {
      const source = ctx.createBufferSource(), level = ctx.createGain();
      source.buffer = wave;
      source.loop = true;
      source.playbackRate.value = rate;
      level.gain.value = 0;
      source.connect(level);
      level.connect(output);
      loops.push(source);
      return {pitch: source.playbackRate, gain: level.gain};
    }
    const engine = bands.map(rpm => ['C', 'L'].map(mode => loop(buffer('E' + rpm + mode), motor, 850 / rpm)));
    const road = loop(buffer('road'), master, .55);
    const tyres = loop(scrub, master);
    const shifts = [buffer('gear.0'), buffer('gear.1')];
    // Одинаковая точка старта сохраняет фазу в парах накат/тяга.
    const start = ctx.currentTime + .01;
    for (const source of loops) source.start(start);
    return {ctx, master, motor, engine, road, tyres, shifts, loops, gear: null, release: 0};
  }

  // Вызывать из обработчика клавиши или кнопки. Не запускаем звук при загрузке страницы.
  async function unlock() {
    const Context = globalThis.AudioContext || globalThis.webkitAudioContext;
    if (!Context) return false;
    if (!audio || audio.ctx.state === 'closed') {
      let ctx;
      try {
        ctx = new Context();
        audio = init(ctx);
        update(850, 0, 0, 0);
        if (!muted) audio.master.gain.setTargetAtTime(.72, ctx.currentTime, .018);
      } catch (error) {
        audio = null;
        if (ctx) ctx.close().catch(() => {});
        console.warn('Не удалось включить двигатель', error);
        return false;
      }
    }
    const current = audio;
    try {
      if (current.ctx.state !== 'running') await current.ctx.resume();
      return current === audio && current.ctx.state === 'running';
    } catch { return false; }
  }

  function update(rpm, pedal, speed, slip, gear) {
    const a = audio;
    if (!a || a.ctx.state === 'closed') return;
    const t = a.ctx.currentTime;
    if (Number.isInteger(gear) && gear !== a.gear) {
      if (a.gear !== null && !muted) {
        const change = a.ctx.createBufferSource(), level = a.ctx.createGain();
        change.buffer = a.shifts[gear > a.gear ? 0 : 1];
        level.gain.value = (gear < 0) !== (a.gear < 0) ? .26 : .34;
        change.connect(level);
        level.connect(a.master);
        change.onended = () => { change.disconnect(); level.disconnect(); };
        change.start(t);
        a.release = t + .14;
      }
      a.gear = gear;
    }

    rpm = clamp(rpm, 850, 6500);
    speed = Math.abs(speed);
    const load = clamp(Math.abs(pedal), 0, 1) * (t < a.release ? .08 : 1);
    const volume = .40 + .42 * load + .24 * rpm / 6500;
    let low = 0;
    while (low < bands.length - 2 && rpm > bands[low + 1]) ++low;
    const k = clamp(Math.log(rpm / bands[low]) / Math.log(bands[low + 1] / bands[low]), 0, 1);
    const coast = .8 * Math.cos(load * halfPi), pull = Math.sin(load * halfPi);
    // Два равномощных перехода, между соседними оборотами и между накатом и тягой.
    for (let i = 0; i < bands.length; ++i) {
      const weight = i === low ? Math.cos(k * halfPi) : i === low + 1 ? Math.sin(k * halfPi) : 0;
      const pair = a.engine[i];
      for (const voice of pair) voice.pitch.setTargetAtTime(rpm / bands[i], t, .025);
      pair[0].gain.setTargetAtTime(weight * volume * coast, t, .032);
      pair[1].gain.setTargetAtTime(weight * volume * pull, t, .032);
    }
    a.motor.frequency.setTargetAtTime(1500 + rpm * .75 + load * 5200, t, .04);
    a.road.pitch.setTargetAtTime(clamp(.55 + speed * .026, .55, 1.5), t, .035);
    a.road.gain.setTargetAtTime(.55 * clamp(speed / 24, 0, 1), t, .055);
    a.tyres.gain.setTargetAtTime(clamp((Math.abs(slip) - 2.2) / 7, 0, 1), t, .028);
  }

  function mute(yes) {
    muted = !!yes;
    if (audio) audio.master.gain.setTargetAtTime(muted ? 0 : .72, audio.ctx.currentTime, .012);
  }

  function stop() {
    const a = audio;
    audio = null;
    if (!a || a.ctx.state === 'closed') return;
    const t = a.ctx.currentTime;
    a.master.gain.setTargetAtTime(0, t, .007);
    for (const source of a.loops) source.stop(t + .05);
    // Захватываем только старый контекст. Новая поездка может уже начаться.
    setTimeout(() => a.ctx.close().catch(() => {}), 65);
  }

  function hit(samples) {
    if (!audio || muted || audio.ctx.state === 'closed') return;
    const source=audio.ctx.createBufferSource();
    source.buffer=audio.ctx.createBuffer(1,samples.length,48000);
    const values=source.buffer.getChannelData(0);
    for (let i=0;i<samples.length;++i) values[i]=samples[i]/32768;
    source.connect(audio.master);
    source.onended=()=>source.disconnect();
    source.start();
  }
  return {unlock, update, mute, stop, hit};
}
