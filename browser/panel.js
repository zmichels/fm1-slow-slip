/* SPDX-License-Identifier: MPL-2.0 */
const svg=$('panel'), P=fm1Panel(svg), NS=svg.namespaceURI
const defs=P.el('defs',{})
function ramp(id,colors,attrs={}){
  const grad=P.el('linearGradient',{id,x1:0,y1:0,x2:0,y2:1,...attrs},defs)
  colors.forEach(([offset,color])=>P.el('stop',{offset,'stop-color':color},grad))
}
ramp('alloy',[[0,'#667073'],[.011,'#424c50'],[.25,'#3b4549'],[1,'#30383b']],{x2:.13})
ramp('dial',[[0,'#646c70'],[.05,'#464e52'],[.22,'#343a3d'],[1,'#171a1d']],{x2:.34})
ramp('cap',[[0,'#596164'],[.06,'#40484b'],[.9,'#303539'],[1,'#292f30']])
ramp('ivory',[[0,'#fff'],[.12,'#edeee7'],[.8,'#daddd5'],[.94,'#d4d8cf'],[1,'#a5aaa4']])
ramp('smoke',[[0,'#adb8b9'],[.08,'#899799'],[.9,'#738383'],[1,'#4f5b5e']])
const body=svg.querySelector('rect')
body.setAttribute('fill','url(#alloy)')
body.setAttribute('stroke','#576166')
body.setAttribute('stroke-width',1.5)
for(const [x,y] of [[40,41],[960,41],[40,315],[960,315]]){
  P.el('circle',{cx:x,cy:y,r:5.4,fill:'#202729',stroke:'#646c6d','stroke-width':.6})
  P.el('path',{d:`M${x-2},${y+2}l4 -4`,stroke:'#0d1112','stroke-width':2})
}
P.text(svg,418,311,'RHEO    /    SLOW SLIP',14).setAttribute('class','tag')
for(const g of [...P.buttons,...P.keys].map(o=>o.g)){
  const face=g.firstChild,lip=face.cloneNode(false)
  lip.setAttribute('transform','translate(0 3)')
  lip.setAttribute('fill','#141718')
  lip.setAttribute('class','lip')
  lip.setAttribute('stroke','#13171a')
  g.prepend(lip)
}
for(const k of Object.values(P.knobs)){
  const {g,x,y,r}=k
  const face=g.querySelector('.knobface')
  const foot=P.el('circle',{cx:x,cy:y+3,r:r+1,fill:'#121619'},g)
  g.insertBefore(foot,face)
  for(let i=-10;i<=10;i++){
    const mark=P.el('path',{d:`M${x} ${y-r-8}v${i%5?2:4}`,stroke:i%5?'#748084':'#a8b6b6','stroke-width':i%5?1:1.7,transform:`rotate(${i*13} ${x} ${y})`},g)
    g.insertBefore(mark,face)
  }
  k.ind.setAttribute('stroke','#f8f7ec')
}
const pages=[
 ['Transect','HOME','Angle Shift Width Touch','Turn ALGORITHM to change sounds. Hold a key and turn knob 1 to reach new grains.'],
 ['Material','ENV','Load Creep Link Heal','Increase Link to spread a slip. Raise Creep to bleed off stress between slips.'],
 ['Layers','EDIT','Grain Domain Whole Solo','The six regions compete for a bass note. Turn knob 4 to hear each layer alone.'],
 ['Rhythm','SEQ','Tempo Grid Swing Pull','Pull draws slips toward the grid. Press SEQ again to shape the hi-hat.'],
 ['Harmony','ARP','Root Scale Span Gravity','Span sets the pitch range across the field. Gravity pulls more plucks to the root.'],
 ['Motion','LFO','Sweep Mirror Pulse Hits','Sweep rotates the line. Mirror pairs keys across its center. Pulse adds load on each beat.'],
 ['Space','FX','Warm Decay Echo Space','Soften the plucks, lengthen their tails or let their echoes overlap.'],
 ['Field','GLO','Seed Mass Bass Chord','On this page ALGORITHM steers stress transfer. Mass sets the bass threshold.'],
 ['Hats','SEQ ×2','Level Rate Ghost Air','SEL toggles the hat. Ghost adds soft ticks after slips. Press SEQ again for Groove.'],
 ['Groove','SEQ ×3','Hat Comp Depth Vary','Try Skip on Hat and 3+3+2 on Comp. Depth shapes Comp. Vary changes each bar. SEL bypasses.']
]
const presets=['Relay','Creep','Rift','Orbit','Still','User']
const roots=['C','C♯','D','E♭','E','F','F♯','G','A♭','A','B♭','B']
const scales=['minor pent.','Dorian','major pent.','minor','Lydian','major','Phrygian']
const patterns=['Skip','3+3+2','Lift','Airy']
const options={11:['All','Grain','Dom','Whole'],13:['1/4','1/8','1/8T','1/16'],16:roots,17:['Min P','Dor','Maj P','Min','Lyd','Maj','Phr'],21:['Off','On'],30:['½','1','2','4'],31:['1','2','4','8'],36:['Even',...patterns],37:['Free',...patterns]}
const values=(i,x)=>options[i]?.[x]??(i===0?x+'°':i===20?x+'°/s':String(x))
const btnNames=['Space','Toggle stress paths','Material','Motion','Layers','Field','Transect','Save user preset','Harmony','Rhythm','Play or pause','Loop one bar of pressure','Lower octave','Raise octave']
const layers=['Grain','Domain','Whole']
const sounds=[
 ['Slip','Pluck','Bass','Chord','The original plucks and breathing chord.','M1 14L5 2 10 14 14 7 18 14 21 10 25 14'],
 ['Knock','Wood','Thud','Hum','Short wooden taps and a pitched low thump.','M1 12H4V3H6V12H12V6H14V12H20V8H22V12H25'],
 ['Bloom','Swell','Bow','Choir','Slow attacks that swell into a low, drifting choir.','M1 8Q7 8 10 4T17 8T25 8'],
 ['Grind','Buzz','Fuzz','Gate','Clipped saws, a rough low octave and a syncopated chord.','M1 13L8 3V13L16 3V13L24 3V13'],
 ['Glass','Bell','Sub','Chime','Inharmonic bells, a soft bass and high ringing overtones.','M1 8Q4 -4 7 8T13 8T19 8T25 8'],
 ['Chip','Pulse','Bass','Arp','Square-edged pulses and a sixteenth-note cycle through the quadrants.','M1 12V4H7V12H13V4H19V12H25']
]
const soundBtns=sounds.map(([name,,,,desc,path],i)=>{
  const b=document.createElement('button')
  b.title=desc
  b.innerHTML='<svg aria-hidden="true" viewBox="0 0 26 16"><path d="'+path+'"/></svg>'+name
  b.onclick=()=>{
    if(info[0]===7)tap(6)
    turn(P.byRole[1],i-info[56])
  }
  $('sounds').append(b)
  const row=document.createElement('div')
  row.innerHTML='<b>'+name+'</b><span>'+desc+'</span>'
  $('soundGuide').append(row)
  return b
})
$('hat').onclick=()=>{turn(P.byRole[0],8-info[0]);tap(1)}
const colors=['lime','gold','ice']
const letters=Array(27),keyMap={}
for(const [keys,map] of [[PANEL_WHITE_K,'qwertyuiasdfghjk'],[PANEL_BLACK_K,'1234567890-']]){
  keys.forEach((id,i)=>{letters[id]=map[i];keyMap[map[i]]=id})
}
const help=$('help'),magnify=$('magnify')
$('bare').onclick=()=>{
  const on=document.body.classList.toggle('bare')
  $('bare').setAttribute('aria-pressed',String(on))
  $('bare').title=on?'Show the browser guide and key labels':'Hide the browser guide and key labels'
}
$('guide').onclick=()=>help.showModal()
$('scope').onclick=$('zoom').onclick=()=>{magnify.showModal();copyLCD()}
for(const dlg of [help,magnify]){
  dlg.querySelector('.close').onclick=()=>dlg.close()
  dlg.addEventListener('click',e=>{if(e.target===dlg&&e.clientX!==0){
    const b=dlg.getBoundingClientRect()
    if(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom)dlg.close()
  }})
}
for(const [name,key,params,hint] of pages){
  const row=document.createElement('div')
  row.innerHTML=`<b>${key}</b><span>${params.split(' ').join(' · ')}<br>${hint}</span>`
  $('table').append(row)
}
const pKnobs=Array.from({length:4},(_,i)=>{
  const btn=document.createElement('button')
  btn.innerHTML='<small></small><b></b>'
  btn.title=`Turn knob ${i+1}`
  $('params').append(btn)
  return btn
})
const layerBtns=layers.map((name,i)=>{
  const b=document.createElement('button')
  b.style.setProperty('--accent',`var(--${colors[i]})`)
  b.innerHTML=`<span>${name}</span><i><em></em></i><small></small>`
  b.title='Solo '+name.toLowerCase()+' or restore the full mix'
  b.onclick=()=>{tap(4); turn(P.byRole[6], (info[27]===i+1?0:i+1)-info[27])}
  $('layers').append(b)
  return b
})
let info,msgTimer
const context2d=id=>$(id).getContext('2d',{alpha:false})
const lcd=context2d('lcd'),field=context2d('field'),large=context2d('large')
const imageData=lcd.createImageData(240,240)
const colorLut=new Uint32Array(65536),rgba=new Uint32Array(imageData.data.buffer)
for(let v=0;v<65536;v++){
  const p=((v>>8)|(v<<8))&65535
  colorLut[v]=0xff000000 | ((p&31)*255/31<<16) | ((p>>5&63)*255/63<<8) | ((p>>11)*255/31|0)
}
function say(msg){
  clearTimeout(msgTimer);$('status').textContent=msg
  msgTimer=setTimeout(()=>$('status').textContent='',2300)
}
function copyLCD(){large.drawImage($('lcd'),0,0)}
function label(el,val){if(el.textContent!==val)el.textContent=val}
function paint({pixels,save,info:a,lights:[b,k,db,dk]}){
  if(save){
    try{localStorage.setItem(storeId,btoa(String.fromCharCode(...save)));say('Saved to User')}
    catch{warn('Storage is disabled. Your User preset is available until you close this page.')}
  }
  for(let i=0;i<pixels.length;i++)rgba[i]=colorLut[pixels[i]]
  lcd.putImageData(imageData,0,0)
  field.drawImage($('lcd'),4,26,232,128,0,0,232,128)
  if(magnify.open)copyLCD()
  P.lights(b|((b>>14&1)<<10),k,db,dk)
  const [page,preset,run,trace,direction,oct,loop,angle]=a
  const [name,key,names,hint]=pages[page],names4=names.split(' ')
  if(info){
    if(info[56]!==a[56])say(sounds[a[56]][4])
    if(info[57]!==a[57])say(a[57]?'Hat on':'Hat off')
    if(info[67]!==a[67])say(a[67]?'Groove on':'Groove bypassed')
    if(info[4]!==direction&&info[1]===preset)say('Drive '+direction+'°')
    if(info[3]!==trace)say(trace?'Transfer paths on':'Transfer paths off')
    if(info[5]!==oct)say('Octave '+(oct>0?'+':'')+oct)
  }
  info=a
  const tone=a[56],on=!!a[57],algo=P.byRole[1]
  soundBtns.forEach((btn,i)=>btn.setAttribute('aria-pressed',String(i===tone)))
  $('hat').setAttribute('aria-pressed',String(on))
  $('hat').style.setProperty('--hit',on?Math.min(1,a[62]*.025):0)
  algo.angle=page===7?direction:tone*52-130
  algo.ind.setAttribute('transform',`rotate(${algo.angle} ${algo.x} ${algo.y})`)
  const desc='ALGORITHM · '+(page===7?'Drive '+direction+'°':sounds[tone][0])
  algo.g.setAttribute('aria-label',desc)
  label(algo.g.querySelector('title'),desc)
  const sel=$('b1'),selLabel='SEL · Toggle '+(page===9?'groove':page===8?'hi-hat':'stress paths')
  sel.setAttribute('aria-label',selLabel)
  sel.setAttribute('aria-pressed',String(page===9?!!a[67]:page===8?on:!!trace))
  label(sel.querySelector('title'),selLabel)
  const seqLabel='SEQ · '+(page===3?'Hats':page===8?'Groove':'Rhythm')
  $('b9').setAttribute('aria-label',seqLabel)
  label($('b9').querySelector('title'),seqLabel)
  label($('patch'),presets[preset])
  label($('patchId'),preset===5?'Saved preset':`Preset 0${preset+1}`)
  $('play').classList.toggle('on',!!run)
  label($('verb'),run?'Pause':'Play')
  label($('key'),roots[a[32]]+' '+scales[a[33]])
  label($('tempo'),a[28]+' BPM')
  label($('run'),run?(loop?(loop===1?'Rec ':'Loop ')+(1+Math.floor(a[55]/24))+'/4':trace?'Paths':'Playing'):a[15]?'Paused':'Ready')
  $('run').classList.toggle('loop',!!loop)
  label($('page'),name);label($('pgbtn'),key)
  label($('hint'),page===9&&!a[67]?'Groove bypassed. Press SEL to hear your patterns again.':
    page===8&&a[27]?'Solo is muting the hat. Click the soloed layer to hear the full mix.':hint)
  pKnobs.forEach((button,i)=>{
    let id=page*4+i
    let val=values(id,id===0?angle:page===9?a[63+i]:a[16+id])
    if(page===8)val=i===0&&!on?'Off':i===1?options[13][a[59]]:String(a[58+i])
    label(button.firstChild,names4[i]);label(button.lastChild,val)
    const k=P.byRole[i+3]
    const title='Knob '+(i+1)+' · '+names4[i]+' '+val
    if(k.g.getAttribute('aria-label')!==title){
      label(k.g.querySelector('title'),title)
      k.g.setAttribute('aria-label',title)
    }
  })
  label($('soloHint'),a[27]?'Tap solo to restore':'Tap to solo')
  layerBtns.forEach((button,i)=>{
    const solo=a[27]===i+1,muted=a[27]&&!solo
    button.setAttribute('aria-pressed',String(solo))
    button.classList.toggle('muted',!!muted)
    label(button.lastChild,solo?'Solo':sounds[tone][1+i])
    button.querySelector('em').style.transform=`scaleX(${muted?0:a[8+i]/100})`
  })
}

function identify(g,name,role='button'){
  g.setAttribute('role',role);g.setAttribute('aria-label',name);g.setAttribute('tabindex','0')
  P.el('title',{},g).textContent=name
}
function tap(id){dispatch('tap',id)}
function turn(k,n){
  if(!n)return
  if(k.role==='master'){
    master=clamp(master+n*72,0,4096)
    dispatch('master',master)
    k.angle=master/4096*270-135
    say('Master '+Math.round(master/4096*100)+'%')
  }else{
    dispatch('enc',k.role,n)
    if(k.role===1)return
    k.angle=(k.angle+n*11)%360
  }
  k.ind.setAttribute('transform',`rotate(${k.angle} ${k.x} ${k.y})`)
}
function wireKnob(el,k){
  let drag
  el.addEventListener('pointerdown',e=>{
    if(e.button!==0||drag)return
    el.setPointerCapture(e.pointerId);k.g.classList.add('pressed')
    drag={y:e.clientY,id:e.pointerId,moved:false}
    if(!context)startAudio()
  })
  el.addEventListener('pointermove',e=>{
    if(drag?.id!==e.pointerId)return
    const px=e.shiftKey?24:k.role<=2?18:5
    let steps=Math.trunc((drag.y-e.clientY)/px)
    if(steps){drag.moved=true;drag.y-=steps*px;turn(k,steps)}
  })
  function drop(e){
    if(drag?.id!==e.pointerId)return
    if(!drag.moved&&e.type==='pointerup')turn(k,e.shiftKey?-1:1)
    drag=null;k.g.classList.remove('pressed')
  }
  for(const type of ['pointercancel','pointerup','lostpointercapture'])el.addEventListener(type,drop)
  let acc=0,prev=0
  el.addEventListener('wheel',e=>{
    if(e.ctrlKey)return
    e.preventDefault()
    let d=e.deltaY
    if(e.timeStamp-prev>130||Math.sign(d)!==Math.sign(acc))acc=0
    prev=e.timeStamp
    acc+=d*(e.deltaMode?16:1)
    const unit=k.role<=2?48:20
    if(Math.abs(acc)>=unit){
      turn(k,-Math.sign(acc)*Math.min(k.role<=2||e.shiftKey?1:4,Math.trunc(Math.abs(acc)/unit)))
      acc=0
    }
  },{passive:false})
  el.addEventListener('keydown',e=>{
    if(['ArrowRight','ArrowUp','Enter','ArrowLeft','ArrowDown'].includes(e.key)){
      e.preventDefault()
      turn(k,e.key==='ArrowLeft'||e.key==='ArrowDown'?-1:1)
    }
  })
}
for(const k of Object.values(P.knobs)){
  identify(k.g,({MASTER:'Master volume',SELECT:'Select page',PRESETS:'Choose preset',ALGORITHM:'Select sound'})[k.label]||k.name)
  wireKnob(k.g,k)
}
P.knobs.MASTER.ind.setAttribute('transform',`rotate(${master/4096*270-135} 105 100)`)
pKnobs.forEach((btn,i)=>wireKnob(btn,P.byRole[3+i]))
$('play').onclick=()=>tap(10)
$('prev').onclick=()=>turn(P.byRole[2],-1)
$('next').onclick=()=>turn(P.byRole[2],1)
$('reset').onclick=()=>{turn(P.byRole[2],5+info[53]);say('Preset restored')}
for(const {g,bit,label:name} of P.buttons){
  g.id='b'+bit
  identify(g,name+' · '+btnNames[bit])
  g.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    g.setPointerCapture(e.pointerId)
    g.classList.add('pressed')
    tap(bit)
  })
  g.addEventListener('lostpointercapture',()=>g.classList.remove('pressed'))
  g.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat)tap(bit)})
}
const held=new Map()
function release(id){
  const note=held.get(id)
  if(note===undefined)return
  held.delete(id)
  if([...held.values()].some(h=>h.i===note.i))return
  P.keys[note.i].g.classList.remove('pressed')
  dispatch('key',note.i,0,0)
}
function hold(id,i,p){
  let note=held.get(id)
  if(note?.i!==i){
    release(id)
    note={i,v:Math.round(43+p*84),force:-1}
    held.set(id,note)
    P.keys[i].g.classList.add('pressed')
  }
  const force=i<20?Math.round(p*950):0
  if(note.force!==force){
    note.force=force
    dispatch('key',i,note.v,force)
  }
}
function slide(e){
  const key=document.elementFromPoint(e.clientX,e.clientY)?.closest('[data-key]')
  let i=key?+key.dataset.key:held.get(e.pointerId)?.i
  if(i===undefined)return
  const r=P.keys[i].g.querySelector('.keyface').getBoundingClientRect()
  hold(e.pointerId,i,clamp((e.clientY-r.top)/r.height,0,1))
}
P.keys.forEach(({g,name},i)=>{
  const f=g.querySelector('.keyface'),x=Number(f.getAttribute('x'))+Number(f.getAttribute('width'))/2
  const upper=f.classList.contains('black'),y=Number(f.getAttribute('y'))+Number(f.getAttribute('height'))-19
  const tag=P.text(g,x,y,letters[i].toUpperCase(),17)
  tag.setAttribute('class','letter')
  if(upper)tag.style.fill='#243434'
  g.dataset.key=i
  identify(g,`${name} · ${letters[i].toUpperCase()} · ${i<20?'velocity and pressure':'velocity'}`)
  g.setAttribute('aria-keyshortcuts',letters[i])
  g.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    e.preventDefault()
    g.setPointerCapture(e.pointerId);slide(e)
  })
  g.addEventListener('pointermove',e=>{if(held.has(e.pointerId))slide(e)})
  for(const ev of ['lostpointercapture','pointerup','pointercancel'])g.addEventListener(ev,e=>release(e.pointerId))
  g.addEventListener('keydown',e=>{if(e.key==='Enter')hold('enter',i,.65)})
})
const keyId=e=>e.code==='Minus'?'-':e.code.replace(/^(Digit|Key)/,'').toLowerCase()
window.addEventListener('keydown',e=>{
  if(e.altKey||e.ctrlKey||e.metaKey||help.open)return
  if(e.code==='Space'){
    e.preventDefault();if(!e.repeat)tap(10);return
  }
  const ch=keyId(e),i=keyMap[ch]
  if(i===undefined)return
  e.preventDefault()
  if(!e.repeat)hold(ch,i,e.shiftKey?.94:.58)
})
window.addEventListener('keyup',e=>release(e.key==='Enter'?'enter':keyId(e)))
function releaseAll(){for(const id of Array.from(held.keys()))release(id)}
window.addEventListener('blur',releaseAll)
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll()})
new SlipBridge({module,master,saved},paint)

// Keep the links usable in an unpacked release without a connection.
if(location.protocol==='file:'){
  const local=[['Installation','../INSTALL.md'],['Controls','../README.md'],['Source & credits','../COMPONENTS.md']]
  document.querySelectorAll('.resources a').forEach((a,i)=>{
    a.href=local[i][1]
    a.textContent=local[i][0]+' ↗'
  })
}
