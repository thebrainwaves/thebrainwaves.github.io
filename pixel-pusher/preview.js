'use strict';

// Derive student and teacher prices in cents from the visible regular prices.
const rates = document.querySelector('.rates');
const chooser = rates.querySelector('.chooser');
const regular = rates.querySelector('tbody').cloneNode(true);
const education = regular.cloneNode(true);
education.querySelectorAll('small').forEach(label => label.textContent = '2 computers');
education.querySelectorAll('td').forEach(cell => {
  const cents = Math.round(Number(cell.textContent.slice(1)) * 100);
  const amount = Math.round(cents / 2) / 100;
  cell.textContent = '$' + amount.toFixed(Number.isInteger(amount) ? 0 : 2);
});
chooser.hidden = false;
for (const button of chooser.children) {
  button.addEventListener('click', () => {
    const discounted = button.dataset.rate === 'education';
    for (const option of chooser.children) option.setAttribute('aria-pressed', option === button);
    rates.querySelector('tbody').replaceWith((discounted ? education : regular).cloneNode(true));
    rates.querySelector('caption').textContent = (discounted ? 'Education' : 'Regular') + ' desktop prices in US dollars';
    rates.querySelector('.note').textContent = discounted
      ? 'USD per license for verified students and teachers, rounded to the nearest cent. Updates are included for year one.'
      : 'USD per license. Annual update fees start after year one.';
  });
}

const viewer = document.querySelector('dialog');
if (typeof viewer.showModal === 'function') {
  document.querySelectorAll('.shot').forEach(link => {
    link.addEventListener('click', event => {
      if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
      event.preventDefault();
      const img = viewer.querySelector('img');
      img.alt = link.querySelector('img').alt;
      img.src = link.href;
      viewer.showModal();
    });
  });
  viewer.querySelector('button').addEventListener('click', () => viewer.close());
  viewer.addEventListener('click', event => {
    if (event.target === viewer) viewer.close();
  });
}

// A silent, procedural sketch. No input devices, media downloads or storage.
function startSketch() {
  const stage = document.querySelector('.stage');
  const canvas = stage.querySelector('canvas');
  const ctx = canvas.getContext('2d');
  if (!ctx) return;
  const pause = stage.querySelector('#pause');
  const modes = stage.querySelector('.modes');
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  let playing = !reduced.matches;
  let visible = false, frame = 0, last = 0, time = 0;
  let w, h, mode = 'wave';
  const { sin, cos, PI } = Math;
  const tau = PI * 2;
  const blue = '#2c6aff', red = '#ff263e';

  function wave(t) {
    // Draw two intersecting ribbons, each with a bright folded edge.
    const d = Math.min(w * .76, h);
    for (let layer = 0; layer < 2; layer++) {
      const gradient = ctx.createLinearGradient(0, 0, w, 0);
      gradient.addColorStop(0, layer ? '#69132e' : '#22178b');
      gradient.addColorStop(.27, layer ? red : '#394dff');
      gradient.addColorStop(.56, layer ? '#ff3264' : '#704dff');
      gradient.addColorStop(.78, layer ? '#f90b2f' : '#2476ff');
      gradient.addColorStop(1, layer ? '#7a0b46' : '#203be1');
      ctx.strokeStyle = gradient;
      const sign = layer ? 1 : -1;
      for (let k = 0; k < 62; k++) {
        const v = k / 61;
        ctx.globalAlpha = .34 + .46 * v;
        ctx.lineWidth = (.65 + v * .46) * Math.max(.82, w / 660);
        ctx.beginPath();
        for (let j = 0; j <= 160; j++) {
          const u = j / 160;
          const x = u * w;
          const env = .35 + .65 * sin(PI * u);
          const a = u * 7.6 + 1.05 * sin(t * .59 + v * 1.9) + v * 1.8 + .4 * t;
          const b = u * 11.8 - v * 2.6 - t * .66 + .5;
          const y = h * .485 + sign * d * env *
            (.225 * sin(a + .4 * layer) + .095 * sin(b + 1.9 * layer) + .047 * cos(u * 18 - v * 3 + t) + .06 * (v - .5));
          ctx.lineTo(x, y);
        }
        ctx.stroke();
      }
    }
  }
  function tunnel(t) {
    const d = Math.min(w,h);
    for (let i = 0; i < 32; i++) {
      const v = ((i + t * 1.85) % 32) / 32;
      const side = d * .06 * Math.exp(3.12 * v);
      ctx.save();
      ctx.translate(w / 2 + cos(t * .42) * d * .045 * (1 - v), h * .48);
      ctx.rotate(v * 1.8 - .65 + .4 * sin(t + v * 3.2));
      ctx.globalAlpha = Math.min(1, 7 * v, 5 * (1 - v));
      ctx.lineWidth = 1.2 + v;
      for (const [offset,color] of [[-1,red],[0,'#622aff'],[1,blue]]) {
        ctx.strokeStyle = color;
        ctx.strokeRect(-side / 2 + offset * side * .018, -side / 2 + offset * side * .012, side, side);
      }
      ctx.restore();
    }
  }
  function orbit(t) {
    const radius = Math.min(w * .42, h * .36);
    for (let k = 0; k < 105; k++) {
      const v = k / 105;
      ctx.beginPath();
      ctx.lineWidth = 1.35;
      ctx.globalAlpha = .72;
      ctx.strokeStyle = v < .5 ? red : blue;
      ctx.ellipse(w / 2 + radius * .33 * cos(v * tau + t), h * .48 + radius * .11 * sin(v * tau), radius * (.86 + .13 * sin(v * 12 - t)), radius * (.39 + .22 * cos(v * 14 + t)), PI * v + t * .25, 0, tau);
      ctx.stroke();
    }
  }

  function draw() {
    ctx.clearRect(0,0,w,h);
    ctx.save();
    ctx.globalCompositeOperation = 'lighter';
    for (const [x,y,c] of [[.73,.37,'#2725b547'],[.26,.58,'#b30d442d']]) {
      const grad = ctx.createRadialGradient(w*x,h*y,0,w*x,h*y,w*.52);
      grad.addColorStop(0,c);
      grad.addColorStop(1,'transparent');
      ctx.fillStyle = grad;
      ctx.fillRect(0,0,w,h);
    }
    ({wave,tunnel,orbit})[mode](time);
    ctx.restore();
  }
  function resize() {
    const scale = Math.min(devicePixelRatio || 1, 2);
    w = stage.clientWidth;
    h = stage.clientHeight;
    canvas.width = Math.round(w * scale);
    canvas.height = Math.round(h * scale);
    ctx.setTransform(scale,0,0,scale,0,0);
    draw();
  }
  function tick(now) {
    if (!last) last = now;
    if (now - last >= 32) {
      time += Math.min(now - last, 80) / 1000;
      last = now;
      draw();
    }
    frame = requestAnimationFrame(tick);
  }
  function sync() {
    cancelAnimationFrame(frame);
    last = 0;
    if (playing && visible && !document.hidden && !viewer.open) frame = requestAnimationFrame(tick);
    pause.setAttribute('aria-label', playing ? 'Pause animation' : 'Play animation');
    stage.classList.toggle('paused', !playing);
  }
  for (const button of modes.children) {
    button.addEventListener('click', () => {
      mode = button.dataset.mode;
      for (const item of modes.children) item.setAttribute('aria-pressed', item === button);
      draw();
    });
  }
  pause.addEventListener('click', () => { playing = !playing; sync(); });
  document.addEventListener('visibilitychange', sync);
  new MutationObserver(sync).observe(viewer, { attributes:true, attributeFilter:['open'] });
  new IntersectionObserver(([entry]) => {visible = entry.isIntersecting; sync();}).observe(stage);
  reduced.addEventListener('change', () => {playing = !reduced.matches; sync();});
  new ResizeObserver(resize).observe(stage);
  resize();
  stage.querySelector('.still').hidden = true;
  canvas.hidden = stage.querySelector('.stage-head').hidden = modes.hidden = false;
  sync();
}
startSketch();
