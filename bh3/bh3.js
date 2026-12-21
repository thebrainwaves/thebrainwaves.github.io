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
