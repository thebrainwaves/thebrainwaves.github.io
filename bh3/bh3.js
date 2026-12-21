'use strict';
const field = document.querySelector('#field');
for (let i = 0; i < 36; i++) {
  const line = document.createElementNS('http://www.w3.org/2000/svg','path');
  const y = i*3.4;
  line.setAttribute('d','M-40 '+(322+y)+' C200 '+(70-y)+' 475 '+(690-y*2)+' 776 '+(210+y)+' S1190 '+(650-y*1.3)+' 1420 '+(201+y)+' Q1550 '+(-55+y*1.6)+' 1660 '+(135+y*.5));
  line.setAttribute('fill','none');
  line.setAttribute('stroke','#ff223c');
  line.setAttribute('stroke-width',i===15 ? 1.6 : .75);
  line.setAttribute('opacity', .12+.56*Math.sin(i/36*Math.PI)**3);
  field.appendChild(line);
}
const dialog = document.querySelector('dialog');
const screenLink = document.querySelector('#screen');
const panel = document.querySelector('#panel');
const controls = Array.from(document.querySelectorAll('figcaption div button'));
document.querySelector('figcaption').hidden = false;
controls.forEach((b,i)=>b.onclick=()=>{
  controls.forEach(c=>c.setAttribute('aria-pressed',String(c===b)));
  panel.src = ['editor.png','motion.png','effects.png'][i];
  panel.alt = 'BH_3 '+b.textContent.toLowerCase()+' controls, step sequencer and keyboard';
  screenLink.href = panel.src;
});
function enlarge(e) {
  if(!dialog.showModal){ if(e.currentTarget!==screenLink)location.href=panel.src;return; }
  e.preventDefault();
  dialog.querySelector('img').src = panel.src;
  dialog.showModal();
}
screenLink.onclick=enlarge;
document.querySelector('#zoom').onclick=enlarge;
dialog.onclick=e=>{if(e.target.tagName!=='IMG')dialog.close()};
const audioEls = Array.from(document.querySelectorAll('audio'));
function clock(sec) {return Math.floor(sec/60)+':'+String(Math.floor(sec%60)).padStart(2,'0')}
audioEls.forEach((a,i)=>{
  const row=a.parentElement, play=row.querySelector('.play'), label=row.querySelector('h3').textContent;
  const wave=row.querySelector('.wave'), slider=wave.querySelector('input'), canvas=wave.querySelector('canvas');
  const time=row.querySelector('time'), ctx=canvas.getContext('2d');
  if(!ctx || typeof peaks==='undefined')return;
  wave.hidden=play.hidden=false;
  a.controls=false;
  function paint() {
    const {width:w,height:h}=canvas.getBoundingClientRect();
    const scale=window.devicePixelRatio||1;
    canvas.width=Math.round(w*scale);
    canvas.height=Math.round(h*scale);
    ctx.scale(scale,scale);
    const f=Number(slider.value)/Number(slider.max);
    const bins=Math.max(1, Math.min(peaks[i].length,Math.floor(w/4)));
    for(let k=0;k<bins;k++){
      const v=peaks[i][Math.floor(k*peaks[i].length/bins)]/100;
      const height=Math.max(3,v*h*.92);
      ctx.fillStyle=k/bins<=f ? '#ff364b' : '#636269';
      ctx.fillRect(k*w/bins,(h-height)/2,Math.max(2,w/bins-2),height);
    }
  }
  function sync() {
    row.classList.toggle('playing',!a.paused);
    play.setAttribute('aria-label',(a.paused?'Play ':'Pause ')+label);
    const at=a.ended?0:a.currentTime;
    slider.value=at;
    slider.setAttribute('aria-valuetext',clock(at)+' of '+clock(Number(slider.max)));
    time.textContent=clock(at>0?at:Number(slider.max));
    paint();
  }
  function fallback(){ a.controls=true; wave.hidden=play.hidden=true; }
  a.addEventListener('error',fallback);
  a.addEventListener('play',()=>{audioEls.forEach(other=>{if(other!==a)other.pause()});sync()});
  ['timeupdate','pause','ended'].forEach(n=>a.addEventListener(n,sync));
  play.onclick=()=>{if(a.paused)a.play().catch(e=>{if(e.name!=='AbortError')fallback()});else a.pause()};
  slider.oninput=()=>{
    a.currentTime=Number(slider.value);
    time.textContent=clock(Number(slider.value));paint();
  };
  if('ResizeObserver' in window)new ResizeObserver(paint).observe(wave);
  else window.addEventListener('resize',paint);
  sync();
});