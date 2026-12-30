/* The page's script.  web/build.sh turns it into old JavaScript (ES5) and puts it into page.html: the PS5's browser
 * showed nothing with the new kind.  So use no functions of the browser here that are younger than 2017 without a way round. */
(function(){
const BRYCE='https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements';
const M=[
{id:'replay',n:'GTA Replay',v:'26',by:'BrianJr03, built on PhialsBasement’s mod',d:'Plays finished missions, strangers and side jobs again, with favorites.',o:'L1 + R3',web:'9896',t:'BrianJr03/gta6-mission-replay-ps5',in:1},
{id:'sliders',n:'GTA Sliders',v:'8',by:'BrianJr03',d:'Body sliders and presets for Lucia and Jason.',o:'R1 + D-pad down, once its in-game menu is on',web:'9897',t:'BrianJr03/gta-sliders',in:1},
{id:'shortcuts',n:'GTA Shortcuts',v:'1.5.0',by:'BrianJr03',d:'Shows every mod’s buttons on the weapon wheel. It also draws the in-game menu of GTA Sliders.',o:'Hold L1',t:'BrianJr03/gta-shortcuts',in:1},
{id:'vimod',n:'VIModLoader',v:'beta 0.35',by:'flashierpeak',d:'Loads Kerosene, SuperGTA, VI Emotes, Homestead and others. Those are switched on its own page.',o:'Its own web page',t:'flashierpeak/VIModLoader',in:1},
{id:'malice',n:'Malice Menu',v:'d82dfd8',by:'Bryce4643',d:'Mod menu. Needs ps5debug-NG, which is switched on with it.',o:'L3 + Square',t:'Bryce4643/Malice-Menu-and-QoL-Enhancements',in:1},
{id:'leonida',n:'Leonida Enhanced',by:'lowbit',d:'Higher frame rate, weather and rain fixes, camera and picture options.',o:'LEONIDA tab in the game’s settings',t:'lowbit/leonida-enhanced-edition'},
{id:'tuner',n:'ViceTuner',by:'HSgod',d:'Unlocks the frame rate, frame generation and VRR.',o:'Its web page',web:'6160',t:'HSgod/ViceTuner'},
{id:'debug',n:'ps5debug-NG',by:'OSR and Pharaoh2k',d:'Does nothing in the game. It is only there for Malice Menu, so it follows that switch.',o:'Nothing to open'}];
const ORDER=['tuner','leonida','vimod','replay','game','debug','malice','shortcuts','sliders'];
const TABS=[['mods','Mods'],['status','Status']];
const all=M.map(m=>m.id),BUILT_IN=[{n:'Everything',on:all},{n:'Only Replay and Sliders',on:['replay','sliders','shortcuts']}];
const by=id=>M.find(m=>m.id===id),$=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';');
const same=(a,b)=>a.length===b.length&&a.every(x=>b.includes(x));
let S=null,last='',lost=false,oops='',tab='mods',sel='replay',dlg=null,from='',tabChosen=false;
const profiles=()=>[...BUILT_IN,...S.profiles.map(p=>({...p,own:1}))];
const busy=()=>S.phase!=='idle';
const ICON={runs:'<path d="M4 12l5 5L20 6"/>',failed:'<path d="M5 5l14 14M19 5L5 19"/>',starting:'<circle cx="12" cy="12" r="8" stroke-dasharray="30 20"/>',next:'<circle cx="12" cy="12" r="3"/>'};
ICON.stays=ICON.runs;
const icon=k=>`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="3" aria-hidden="true">${ICON[k]}</svg>`;
const count=k=>M.filter(m=>S.mods[m.id]===k).length;
function status(){
 const bad=count('failed');
 return{idle:'Nothing is running',starting:'Starting the mods',stopping:'Stopping the mods',left:'Stop the mods first',running:bad?`${count('runs')} running, ${bad} did not load`:`${count('runs')} running`}[S.phase];
}
function modRow(m){
 const on=S.on.includes(m.id),lock=m.id==='debug',gone=on&&S.unlisted.includes(m.id);
 const note=gone?(m.id==='tuner'?'Not in Payload Manager’s list, so it is left out':'Not in Payload Manager’s list yet. Add it there'):lock?(on?'On, because Malice Menu needs it':'Off, because Malice Menu is off'):m.o;
 return`<button class="mod ${on?'':'off'}" id="m-${m.id}" role="switch" aria-checked="${on}" ${lock?'aria-disabled="true"':''} data-a="toggle" data-v="${m.id}"><span><b>${m.n}</b><small>${note}</small></span><span class="w">${on?'On':'Off'}</span><span class="sw"></span></button>`;
}
function detail(){
 const m=by(sel);
 const page=m.web?`<dt>Web page</dt><dd>${S.mods[m.id]==='runs'?`<a id="web" href="http://${location.hostname}:${m.web}/">port ${m.web}</a>`:`port ${m.web}, while it runs`}</dd>`:'';
 return`<h2>${m.n}</h2><p>${m.d}</p><dl><dt>Made by</dt><dd>${m.by}</dd>${m.v?`<dt>Version</dt><dd>${m.v}</dd>`:''}<dt>Open with</dt><dd>${m.o}</dd>${page}<dt>Comes from</dt><dd>${m.in?'This pack':'Payload Manager’s list'}</dd></dl><div class="row"><a class="btn" id="src" href="https://github.com/${m.t}">${m.id==='malice'?'Bryce4643’s code on GitHub':'See it on GitHub'}</a></div>`;
}
const V={
mods(){
 const P=profiles(),at=P.findIndex(p=>same(p.on,S.on)),waiting=S.phase!=='idle'&&S.phase!=='left'&&!same(S.ran,S.on);
 return`<div class="row" role="group" aria-label="Profiles">${P.map((p,i)=>`<button class="btn" id="p-${i}" aria-pressed="${i===at}" data-a="profile" data-v="${i}">${esc(p.n)}</button>`).join('')}${at<0?'<button class="btn" id="save" data-a="ask" data-v="save">Save as a profile</button>':''}${at>=0&&P[at].own?'<button class="btn" id="del" data-a="ask" data-v="drop">Delete this profile</button>':''}</div>
 ${waiting?'<p class="say">Your changes apply the next time the mods start.</p>':''}
 <div class="two"><div><h3>In this pack</h3><div class="list">${M.filter(m=>m.in).map(modRow).join('')}</div><h3>From Payload Manager’s list</h3><div class="list">${M.filter(m=>!m.in).map(modRow).join('')}</div></div><aside id="detail">${detail()}</aside></div>`;
},
status(){
 const rows=ORDER.filter(x=>S.mods[x]!=='off');
 const T={runs:'Running',failed:'Did not load',starting:'Starting',next:'Next',stays:'Off, but still running until the PS5 restarts'};
 return`<div class="two"><div class="list">${rows.length?rows.map(x=>{const k=S.mods[x],m=by(x);return`<div class="step ${k==='next'?'wait':k==='failed'?'bad':''}">${icon(k)}<b>${m?m.n:'GTA VI'}</b><span>${m?T[k]:k==='runs'?'Save loaded':k==='starting'?'Waiting for you':'Next'}</span></div>`}).join(''):S.phase==='idle'?'<h2>Nothing is running</h2><p>Choose your mods and press Start. Each one shows up here as it loads.</p>':'<h2>'+status()+'</h2>'}</div>
 <aside style="position:static"><h3 style="margin:0">Log</h3><pre>${esc(S.log)}</pre></aside></div>`;
}};
const D={
save:()=>`<h2>Name this profile</h2><label for="pname">It remembers which mods are on. You can keep the name as it is.</label><input id="pname" maxlength="30" autocomplete="off" value="${free()}"><div class="row"><button class="btn main" id="d-yes" data-a="save">Save</button>`,
drop:()=>`<h2>Delete this profile?</h2><p>The mods stay switched as they are.</p><div class="row"><button class="btn main" id="d-yes" data-a="drop">Delete</button>`,
stop:()=>`<h2>Stop the mods?</h2><p>Save by hand and close GTA VI first. Leonida, ViceTuner and ps5debug-NG keep running.</p><div class="row"><button class="btn main" id="d-yes" data-a="stop">GTA VI is closed, stop them</button>`};
function free(){let i=1;while(S.profiles.some(p=>p.n==='My profile '+i))++i;return'My profile '+i}
function draw(focus){
 const keep=focus||document.activeElement?.id,y=scrollY;
 $('state').textContent=lost?'Stopped':S?`${S.version} · ${status()}`:'';
 if(lost||!S){$('tabs').innerHTML=$('bar').innerHTML='';
  $('main').innerHTML=lost?`<h2>GTA Mod Pack has stopped</h2><p>Start it again in Payload Manager. This page then comes back by itself.</p><p style="color:var(--soft)">What went wrong: ${esc(why)}</p>`:'<p>Loading</p>';return}
 $('tabs').innerHTML=TABS.map(([k,n])=>`<button role="tab" id="t-${k}" aria-selected="${tab===k}" data-a="tab" data-v="${k}">${n}</button>`).join('');
 $('main').innerHTML=(oops?`<p class="bad-line" role="alert">${esc(oops)}</p>`:S.says?`<p class="say" role="status" style="white-space:pre-line">${esc(S.says)}</p>`:'')+V[tab]();
 const n=S.on.length;
 $('bar').innerHTML=(S.phase==='stopping'?'<button class="btn main big" id="go" disabled>Stopping the mods</button>':S.phase==='idle'?`<button class="btn main big" id="go" data-a="start" ${n?'':'disabled'}>${n?`Start ${n} mod${n>1?'s':''}`:'No mods are on'}</button>`:`<button class="btn main big" id="go" data-a="ask" data-v="stop">Stop the mods</button>`)+
 `<button class="auto" id="auto" role="switch" aria-checked="${S.by_itself}" data-a="auto"><span class="sw"></span><span>Start by itself next time</span></button><div class="hint"><span><b>D-pad</b> move</span><span><b>Cross</b> choose</span><span><b>L1</b> back</span></div>`;
 if(!dlg)($(keep)||(document.body.classList.contains('pad')?$('go'):null))?.focus({preventScroll:true});
 scrollTo(0,y);
}
function box(){
 $('dialog').innerHTML=dlg?`<div class="veil"><div class="box" role="dialog" aria-modal="true">${D[dlg]()}<button class="btn" id="d-no" data-a="close">Cancel</button></div></div></div>`:'';
 if(dlg)$(dlg==='save'?'d-yes':'d-no').focus(); /* a second press by mistake stops nothing */
}
/* XMLHttpRequest, not fetch: the PS5's browser is known to get along with it. */
function ask(how,path,body,then){
 const x=new XMLHttpRequest();x.open(how,path);x.timeout=6000;
 if(how==='POST')x.setRequestHeader('X-GTA-Mod-Pack','1');
 x.onload=()=>then(x.status,x.responseText);x.onerror=()=>then(0,'no connection');x.ontimeout=()=>then(0,'no answer in 6 seconds');
 x.send(body);
}
let asking=false,why='',misses=0;
function read(then){
 if(asking&&!then)return;
 asking=true;
 ask('GET','/state?'+Date.now(),null,(code,t)=>{
  asking=false;
  if(code===200){
   misses=0;
   if(t!==last||lost){const before=lost?null:S;S=JSON.parse(t);last=t;if(lost){lost=false;oops='';tab=S.phase==='idle'?'mods':'status'}
    if(!before&&S.phase!=='idle'&&!tabChosen)tab='status';
    draw()}
  }else{why=code?'answer '+code:t;if(!lost&&(++misses>2||!S)){lost=true;dlg=null;box();draw()}}
  if(then)then();
 });
}
function send(path,body,then){
 oops='';
 ask('POST',path,body||'',(code,t)=>{if(code!==200)oops=t||'That did not work.';last='';read(()=>{if(then)then(!oops)})});
}
let guarded=false;
const guard=()=>{if(!guarded){guarded=true;history.pushState(1,'')}};
function go(k,focus){tab=k;tabChosen=true;oops='';if(k!=='mods')guard();draw(focus)}
function close(){dlg=null;box();draw(from)}
const A={
tab(v){go(v,'t-'+v)},
toggle(v){sel=v;if(v==='debug')return draw('m-debug');
 S.on=S.on.includes(v)?S.on.filter(x=>x!==v):[...S.on,v];
 S.on=all.filter(x=>x==='debug'?S.on.includes('malice'):S.on.includes(x));draw('m-'+v);send('/on',S.on.join())},
profile(v){S.on=[...profiles()[v].on];draw('p-'+v);send('/on',S.on.join())},
ask(v){from=document.activeElement?.id||'go';dlg=v;guard();box()},
close,
save(){const n=$('pname').value.trim()||free();from='t-mods';close();send('/profile',n+'\n'+S.on.join(),()=>{const i=profiles().findIndex(p=>p.n===n);$('p-'+i)?.focus()})},
drop(){const p=profiles().find(p=>p.own&&same(p.on,S.on));from='t-mods';close();if(p)send('/drop',p.n)},
start(){send('/start','',ok=>{if(ok)go('status','t-status')})},
stop(){from='go';close();send('/stop','',ok=>{if(ok)go('status','go')})},
auto(){S.by_itself=!S.by_itself;draw('auto');send('/by-itself',S.by_itself?'1':'0')}
};
/* L1 on the PS5, or a browser's back button: closes what is open, then goes to Mods, and only then leaves. */
addEventListener('popstate',()=>{guarded=false;if(dlg){if(tab!=='mods')guard();close()}else if(tab!=='mods')go('mods','t-mods')});
function act(b){if(b&&!b.disabled){if(b.dataset.a){if(b.id)b.focus();A[b.dataset.a](b.dataset.v)}}}
/* The D-pad comes as arrow keys, and Cross as a click where the pointer is.  After the D-pad, Cross means the marked one. */
let pad=false,keyAt=0,px=-1,py=-1,mine=false;
const setPad=on=>{pad=on;document.body.classList.toggle('pad',on)};
addEventListener('mousemove',e=>{
 if(Date.now()-keyAt<500||px<0){px=e.clientX;py=e.clientY;return}
 if(Math.hypot(e.clientX-px,e.clientY-py)<12)return;
 px=e.clientX;py=e.clientY;if(pad)setPad(false)});
addEventListener('mousedown',e=>{if(pad)e.preventDefault()},true);
addEventListener('click',e=>{
 if(mine)return;
 if(pad&&e.detail){e.preventDefault();e.stopPropagation();const h=document.activeElement;
  if(h?.tagName==='A'){mine=true;h.click();mine=false}else if(h?.dataset?.a)act(h);return}
 act(e.target.closest('[data-a]'))},true);
const show=e=>{if(pad&&e.type==='mouseover')return;const b=e.target.closest?.('.mod');if(b&&sel!==b.dataset.v){sel=b.dataset.v;$('detail').innerHTML=detail()}};
document.addEventListener('focusin',show);document.addEventListener('mouseover',show);
addEventListener('keydown',e=>{
 if(e.ctrlKey||e.altKey||e.metaKey||!S||lost)return;
 const typing=e.target.tagName==='INPUT',k=e.key;
 if(k==='Escape'){if(dlg)close();else if(tab!=='mods')go('mods','t-mods');return}
 if(typing&&k==='Enter'){e.preventDefault();return A.save()}
 const dir={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[k];
 if(!dir||(typing&&dir[0]))return;
 e.preventDefault();keyAt=Date.now();setPad(true);move(dir);
});
function move(dir){
 const root=dlg?$('dialog'):document,here=document.activeElement;
 if(!here||here===document.body||!root.contains(here))return $(dlg?'d-no':tab==='mods'?'m-'+sel:'go').focus();
 if(dir[0]<0&&here.closest('#detail'))return $('m-'+sel).focus();
 const first=$('main').querySelector('button,a[href]');
 if(dir[1]>0&&!dlg&&here.closest('nav')&&first)return first.focus();
 const a=here.getBoundingClientRect();let best,min=1e9;
 for(const x of root.querySelectorAll('button:not(:disabled),a[href],input')){
  if(x===here||!x.offsetParent)continue;
  const b=x.getBoundingClientRect(),gap=dir[0]?(dir[0]>0?b.left-a.right:a.left-b.right):(dir[1]>0?b.top-a.bottom:a.top-b.bottom);
  if(gap<-4)continue;
  const side=dir[0]?Math.max(0,b.top-a.bottom,a.top-b.bottom):Math.max(0,b.left-a.right,a.left-b.right),off=dir[0]?Math.abs(b.top-a.top):Math.abs(b.left-a.left);
  const s=Math.max(0,gap)+side*3+off*.05;if(s<min)min=s,best=x}
 best?.focus({preventScroll:true});best?.scrollIntoView({block:'nearest'});
}
let ticks=0;
read();setInterval(()=>{if(!document.hidden||++ticks%5===0)read()},1000);
sendNote('the script runs');
})();
