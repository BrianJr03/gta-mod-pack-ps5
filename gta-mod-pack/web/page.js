/* The page's script.  web/build.sh turns it into old JavaScript (ES5) and puts it into page.html: the PS5's browser
 * showed nothing with the new kind.  So use no functions of the browser here that are younger than 2017 without a way round. */
(function(){
const M=[
{id:'replay',n:'GTA Replay',v:'26',by:'BrianJr03, built on PhialsBasement’s mod',d:'Plays finished missions, strangers and side jobs again, with favorites.',o:'L1 + R3',web:'9896',t:'BrianJr03/gta6-mission-replay-ps5',in:1},
{id:'sliders',n:'GTA Sliders',v:'8',by:'BrianJr03',d:'Body sliders and presets for Lucia and Jason.',o:'R1 + D-pad down, once its in-game menu is on',web:'9897',t:'BrianJr03/gta-sliders',in:1},
{id:'shortcuts',n:'GTA Shortcuts',v:'1.5.0',by:'BrianJr03',d:'Shows every mod’s buttons on the weapon wheel. It also draws the in-game menu of GTA Sliders.',o:'Hold L1',t:'BrianJr03/gta-shortcuts',in:1},
{id:'vimod',n:'VIModLoader',v:'beta 0.35',by:'flashierpeak',d:'Loads Kerosene, SuperGTA, VI Emotes, Homestead and others. Those are switched on its own page.',o:'Its own web page, on the TV',t:'flashierpeak/VIModLoader',in:1},
{id:'malice',n:'Malice Menu',v:'d82dfd8',by:'Bryce4643',d:'Mod menu. Needs ps5debug-NG, which is switched on with it.',o:'L3 + Square',t:'Bryce4643/Malice-Menu-and-QoL-Enhancements',in:1},
{id:'leonida',n:'Leonida Enhanced',by:'lowbit',d:'Higher frame rate, weather and rain fixes, camera and picture options.',o:'LEONIDA tab in the game’s settings',t:'lowbit/leonida-enhanced-edition'},
{id:'tuner',n:'ViceTuner',by:'HSgod',d:'Unlocks the frame rate, frame generation and VRR.',o:'Its web page',web:'6160',t:'HSgod/ViceTuner'},
{id:'debug',n:'ps5debug-NG',by:'OSR and Pharaoh2k',d:'Does nothing in the game. It is only there for Malice Menu, so it follows that switch.',o:'Nothing to open'}];
const TABS=[['mods','Mods'],['status','Status'],['updates','Updates'],['settings','Settings']];
const LAYOUTS=[['start','Start first'],['launcher','Launcher']],THEMES=[['teal','Night teal'],['neon','Neon'],['blue','Deep blue'],['ember','Ember']];
/* The list of versions, newest first: {"versions":[{"version":"3.21","date":"2026-12-30","size":1,"sha256":"...","url":"...","notes":["..."]}]} */
// Released packs only take the repo's old name, so versions.json keeps it; both are fine here.
const LIST='https://raw.githubusercontent.com/BrianJr03/gta6-mod-manager-ps5/main/versions.json',FROM=/^https:\/\/raw\.githubusercontent\.com\/BrianJr03\/gta6-mod-(manager|pack)-ps5\//;
const BUILT_IN=[{n:'Everything',on:null},{n:'Only Replay and Sliders',on:['replay','sliders','shortcuts']}];
/* The added ones: x0, x1, ...  miss: 1 its file is gone, 2 it left Payload Manager's list.  Either way it is left out at Start. */
const extra=()=>S.added.map(a=>({id:a.id,n:esc(a.n),x:1,o:place(a.id),file:a.file,web:a.port||'',path:a.path,miss:a.missing?1:S.unlisted.includes(a.id)?2:0})),mods=()=>M.concat(extra());
const gone=id=>{const m=by(id);return!!(m&&m.miss)};
const by=id=>mods().find(m=>m.id===id),name=id=>id==='game'?'GTA VI':by(id).n,$=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';');
/* found: undefined not asked yet, null no answer.  load: a new version on its way.  going: the version that is being started. */
let found,checking=false,load=null,going='',goingAt=0,first='';
const newer=(a,b)=>{const x=a.split('.').map(Number),y=b.split('.').map(Number);for(let i=0;i<Math.max(x.length,y.length);++i){const d=(x[i]||0)-(y[i]||0);if(d)return d>0}return false};
const fresh=()=>found&&newer(found.version,newer(S.use,S.version)?S.use:S.version)?found:null;
const onTv=location.hostname==='127.0.0.1'||location.hostname==='localhost';
/* The laptop keeps the tab in the address (#status), so a link, a reload and back and forward all find it.  The TV always opens on Mods. */
const fromHash=()=>{const h=location.hash.slice(1);return TABS.some(t=>t[0]===h)?h:'mods'};
let S=null,last='',lost=false,oops='',tab=onTv?'mods':fromHash(),sel='',dlg=null,from='',tabChosen=!onTv&&!!location.hash,ordering=false,warned=false,drawn=0,custom=false;
/* The Launcher's home: the profiles as tiles.  "Customize mods" (custom) shows the list of Start first instead. */
const home=()=>S.layout==='launcher'&&!custom;
/* What a choice comes to: the mods that are on, in their order. */
const key=(on,order)=>order.filter(x=>on.includes(x)).join();
/* The order that was tested, for the pack's own mods. */
const USUAL=['tuner','leonida','vimod','replay','game','debug','malice','shortcuts','sliders'];
const usualNow=()=>S.order.filter(x=>USUAL.includes(x)&&(x==='game'||S.on.includes(x))).join()===USUAL.filter(x=>x==='game'||S.on.includes(x)).join();
/* The added ones stay behind the mod that they follow now. */
function tidied(o){
 const first=[],behind={};let last='';
 o.forEach(x=>{if(USUAL.includes(x))last=x==='debug'?last:x;else if(last)(behind[last]=behind[last]||[]).push(x);else first.push(x)});
 return USUAL.reduce((all,x)=>all.concat(x,behind[x]||[]),first);
}
/* ViceTuner stops VI.QSSR, so while both are there only one is on (the pack sees to it).  S.qssr: the QSSR ones then. */
const qOn=()=>S.qssr.find(x=>S.on.includes(x));
const profiles=()=>BUILT_IN.map(p=>({n:p.n,on:p.on||mods().map(m=>m.id).filter(x=>x!=='tuner'||!S.qssr.length),order:tidied(S.order)})).concat(S.profiles.map(p=>(p.own=1,p)));
const isNow=p=>key(p.on,p.order)===key(S.on,S.order);
/* The profile of the mods that are on now, the user's own first; -1 for none. */
const nowAt=P=>{const own=P.findIndex(p=>p.own&&isNow(p));return own<0?P.findIndex(isNow):own};
const choice=()=>S.on.join()+'\n'+S.order.join();
function place(id){
 const i=S.order.indexOf(id),g=S.order.indexOf('game');
 return i<g?'Starts before GTA VI is opened':'Starts after your save is loaded';
}
const busy=()=>S.phase!=='idle';
const ICON={runs:'<path d="M4 12l5 5L20 6"/>',failed:'<path d="M5 5l14 14M19 5L5 19"/>',starting:'<circle cx="12" cy="12" r="8" stroke-dasharray="30 20"/>',next:'<circle cx="12" cy="12" r="3"/>'};
ICON.stays=ICON.runs;
const icon=k=>`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="3" aria-hidden="true">${ICON[k]}</svg>`;
const count=k=>mods().filter(m=>S.mods[m.id]===k).length;
function status(){
 const bad=count('failed');
 return{idle:'Nothing is running',starting:'Starting the mods',stopping:'Stopping the mods',left:'Stop the mods first',running:bad?`${count('runs')} running, ${bad} did not load`:`${count('runs')} running`}[S.phase];
}
/* A switch on a row: the mods, and the settings.  Every home layout builds its rows with it. */
const sw=(id,a,on,label,note,more,w)=>`<button class="mod${on?'':' off'}" id="${id}" role="switch" aria-checked="${on}" data-a="${a}"${more||''}><span><b>${label}</b>${note?`<small>${note}</small>`:''}</span><span class="w">${w||(on?'On':'Off')}</span><span class="sw"></span></button>`;
const MISS=['','Its file is gone','Not in Payload Manager’s list'];
function pairNote(m,on){
 const q=qOn();
 if(m.id==='tuner')return!on&&q?`Off, because ${name(q)} is on. ViceTuner stops QSSR.`:'';
 return!S.qssr.includes(m.id)?'':on?'On, so ViceTuner stays off':S.on.includes('tuner')?'Off, because ViceTuner is on. ViceTuner stops QSSR.':'';
}
function modRow(m){
 if(m.miss)return sw('m-'+m.id,'toggle',false,m.n,MISS[m.miss]+', so it is left out',` data-v="${m.id}" aria-disabled="true"`,`<span class="miss">${icon('failed')}Missing</span>`);
 const on=S.on.includes(m.id),lock=m.id==='debug',gone=on&&S.unlisted.includes(m.id),list='Not in Payload Manager’s list';
 return sw('m-'+m.id,'toggle',on,m.n,gone?list+(m.id==='tuner'?', so it is left out':' yet. Add it there'):lock?(on?'On':'Off')+', because Malice Menu '+(on?'needs it':'is off'):pairNote(m,on)||m.o,` data-v="${m.id}"`+(lock?' aria-disabled="true"':''));
}
/* The mod's own page, while it runs: in a tab of its own on a computer, in this one on the TV. */
const url=m=>`http://${location.hostname}:${m.web}/`;
const pageLink=(m,c,k)=>m.web&&S.mods[m.id]==='runs'?`<a class="${c}" id="${k}-${m.id}" href="${url(m)}" ${onTv?'':`target="gta-${m.id}"`} aria-label="Open the page of ${m.n}">Open page</a>`:'';
/* A mod in its place.  After "Change order", with an arrow for one place up and one for one place down. */
function line(id){
 const m=by(id),arrow=(k,dir,word,d)=>`<button class="arrow" id="${k}-${id}" data-a="${k}" data-v="${id}" aria-label="Start ${m.n} ${word}" ${moved(id,dir)?'':'disabled'}><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="3" aria-hidden="true"><path d="${d}"/></svg></button>`;
 return`<div class="line" data-m="${id}">${modRow(m)}${pageLink(m,'arrow open','w')}${!ordering?'':id==='debug'?'<span class="pin"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 11h12v9H6zM9 11V8a3 3 0 0 1 6 0v3"/></svg>Pinned</span>':arrow('up',-1,'earlier','M5 15l7-7 7 7')+arrow('down',1,'later','M5 9l7 7 7-7')}</div>`;
}
function detail(){
 const m=by(sel)||M[0];
 if(m.miss)return`<h2>${m.n}</h2><p class="bad-line miss">${icon('failed')}${MISS[m.miss]}, so it is left out when the mods start.</p>${m.path?`<p>It was at ${esc(m.path)}</p>`:''}
 <p>Put the .elf back in Payload Manager, and it is found again the next time the mods start. Or remove it from this list.${onTv?' You can also do this on a computer: open port 9895 of this PS5’s address there.':''}</p>
 <div class="row"><button class="btn" id="remove" data-a="ask" data-v="remove">Remove</button></div><p class="soft">You added it from Payload Manager’s list: ${esc(m.file)}.</p>`;
 if(m.x){
  return`<h2>${m.n}</h2><p>${m.o}. Use Change order to move it to where it works best.</p>
 ${onTv?(m.web?`<p>Its web page is on port ${m.web}.</p>`:''):`<label class="port" for="port">Port of its web page, if it has one <input id="port" inputmode="numeric" maxlength="5" autocomplete="off" value="${m.web}"></label>`}
 <div class="row"><button class="btn" id="remove" data-a="ask" data-v="remove">Remove</button></div><p class="soft">You added it from Payload Manager’s list: ${esc(m.file)}. It is started as it is, and the manager can’t tell if it works in the game.</p>`;
 }
 const page=m.web?`<dt>Web page</dt><dd>${S.mods[m.id]==='runs'?`<a id="web" href="${url(m)}" ${onTv?'':`target="gta-${m.id}"`}>port ${m.web}</a>`:`port ${m.web}, while it runs`}</dd>`:'';
 return`<h2>${m.n}</h2><p>${m.d}</p><dl><dt>Made by</dt><dd>${m.by}</dd>${m.v?`<dt>Version</dt><dd>${m.v}</dd>`:''}<dt>Open with</dt><dd>${m.o}</dd>${page}<dt>Comes from</dt><dd>${m.in?'This pack':'Payload Manager’s list'}</dd></dl>${onTv?'':`<div class="row"><a class="btn" id="src" href="https://github.com/${m.t}">${m.id==='malice'?'Bryce4643’s code':'GitHub'}</a></div>`}`;
}
/* "Stop the mods when GTA VI closes", with a switch for each added mod: on as Reset has it, VI.QSSR off. */
const closing=()=>`<h2>When GTA VI closes</h2>${sw('closed','closed',S.stop_on_close,'Stop the mods when GTA VI closes','A few seconds after the game is gone, the same as Reset. Then the mods are ready to start again.')}${S.stop_on_close?S.added.map(a=>sw('c-'+a.id,'also',a.also,`Stop ${esc(a.n)}`,a.also?(a.stays?'It is sent again with the next Start':'Stopped with the others'):'It keeps running for the next run of the game',` data-v="${a.id}"`)).join(''):''}`;
const btn=(id,a,v,text,more,c)=>`<button class="btn${c?' '+c:''}" id="${id}" data-a="${a}"${v===''?'':` data-v="${v}"`}${more||''}>${text}</button>`;
function profileRow(){
 const P=profiles(),at=nowAt(P),own=at>=0&&P[at].own;
 return`<div class="row" role="group" aria-label="Profiles">${P.map((p,i)=>btn('p-'+i,'profile',i,esc(p.n),` aria-pressed="${i===at}"`)).join('')}${!own&&(at<0||S.added.some(a=>S.on.includes(a.id)))?btn('save','ask','save','Save as a profile'):''}${own?btn('del','ask','drop','Delete this profile'):''}</div>`;
}
/* Launcher: the profiles as tiles, the way into the list, and the last run.  On a computer the list sits beside them. */
function launcher(){
 const P=profiles(),at=nowAt(P),up=fresh(),r=P.find(p=>key(p.on,p.order)===key(S.ran,S.ran_order)),n=k=>k+' mod'+(k===1?'':'s');
 const tile=(p,i)=>btn('p-'+i,'profile',i,`${esc(p.n)}<small>${i===at?icon('runs')+'Selected · ':''}${n(p.on.filter(x=>!gone(x)).length)}</small><small class="ms">${p.order.filter(x=>p.on.includes(x)&&by(x)&&!gone(x)).map(x=>`<span>${name(x)}</span>`).join('')}</small>`,` aria-pressed="${i===at}"`,'tile');
 const tiles=`<div><h3>Profiles</h3><div class="tiles${P.length<5?' few':''}" role="group" aria-label="Profiles">${P.map(tile).join('')}${S.profiles.length<8?btn('save','ask','save','+ New profile<small class="ms">Keeps the mods that are on now</small>','','tile new'):''}</div></div>
 <div class="foot">${btn('custom','custom','','<b>Customize mods</b><small>Switch them one by one, or change the order</small>','','wide')}<div class="strip">${S.ran.length?`<h3>Last run</h3><p><b>${r?esc(r.n):n(S.ran.length)}</b>${S.phase==='idle'?'':' · '+status()}</p>`:'<p class="soft">Nothing has run yet since GTA 6 Mod Manager started.</p>'}</div></div>`;
 return onTv?`<div class="stack">${tiles}</div>`:`<div class="two"><div class="stack">${tiles}<aside class="card"><h2>Updates</h2><p>${up?`Version ${esc(up.version)} is ready.`:`You have version ${S.version}.`}</p><div class="row">${btn('upd','tab','updates','Open Updates')}</div></aside></div>${groups()}</div>`;
}
/* The mods in two groups, around the moment GTA VI opens.  The profiles sit beside them, above the details, so the list fits the TV. */
function groups(){
 const g=S.order.indexOf('game'),part=(a,b)=>S.order.slice(a,b).map(line).join('')||'<p class="soft">None</p>';
 return`<div class="list"><div class="row"><h3>Before GTA VI</h3><span class="row tools">${btn('order','order','',ordering?'Done':'Change order')+btn('add','ask','add','Add a mod')+(custom?btn('custom','custom','','Back to profiles'):'')}</span></div>${part(0,g)}<h3>After your save loads</h3>${part(g+1)}</div>`;
}
const V={
mods(){
 const waiting=S.phase!=='idle'&&S.phase!=='left'&&key(S.ran,S.ran_order)!==key(S.on,S.order);
 return(waiting?'<p class="say">Your changes apply the next time the mods start.</p>':'')+(qOn()&&S.tuner_runs?`<p class="say">ViceTuner is still running, so ${name(qOn())} can’t work yet. Stopping the mods doesn’t end ViceTuner: Restart the PS5, then start the mods.</p>`:'')+(usualNow()?'':`<div class="say row"><span>The pack’s mods are not in their standard order, so some may not load.</span>${btn('usual','usual','','Standard order')}</div>`)+(home()?launcher():`<div class="two home">${groups()+profileRow()}<aside id="detail">${detail()}</aside></div>`);
},
status(){
 const rows=S.ran_order.filter(x=>S.mods[x]&&S.mods[x]!=='off');
 const T={runs:'Running',failed:'Did not load',starting:'Starting',next:'Next',stays:'Off, but still running until the PS5 restarts'};
 return`<div class="two"><div class="list">${rows.length?rows.map(x=>{const k=S.mods[x],m=by(x);return`<div class="step ${k}">${icon(k)}<b>${m?m.n:'GTA VI'}</b><span>${m?m.x&&k==='runs'?'Started':m.x&&k==='failed'?m.miss?'File missing':'Did not start':T[k]:k==='runs'?'Save loaded':k==='starting'?'Waiting for you':'Next'}</span>${m?pageLink(m,'go','s'):''}</div>`}).join(''):S.phase==='idle'?'<h2>Nothing is running</h2><p>Choose your mods and press Start. Each one shows up here as it loads.</p>':'<h2>'+status()+'</h2>'}
 <p class="soft">A mod still runs but this page says that nothing is running? Use Reset in Settings.</p></div>
 <aside style="position:static"><h3 style="margin:0">Log</h3><pre>${esc(S.log)}</pre></aside></div>`;
},
settings(){
 return`<div class="two"><div class="stack"><h2>Starting</h2>${sw('auto','auto',S.by_itself,'Start the mods by themselves','As soon as GTA 6 Mod Manager starts in Payload Manager')}
 <p class="soft">Each time, the PS5 shows a note on how to turn it off again.</p>${closing()}<h2>Pages of the mods</h2>
 <p>GTA Replay, GTA Sliders and ViceTuner have web pages. While such a mod runs, “Open page” is shown next to it. For a mod that you added, choose it on the Mods page on a computer and type its port.</p>
 ${onTv?'<p class="soft">On a computer, this page can also open them by itself. To switch that on, open port 9895 of this PS5 there and go to Settings.</p>':sw('pages','pages',autoOpen,'Open them by themselves on this computer')+`
 <p class="soft">Each one opens in a new tab as soon as its mod runs. Keep this page open, and allow pop-ups for it in your browser. This is remembered in this browser only.</p>`}<p>VIModLoader’s page can only be opened on the PS5 itself, so there is no link to it on a computer.</p></div>
 <aside><h2>Look</h2><h3>Home layout</h3><div class="row" role="group" aria-label="Home layout">${LAYOUTS.map(([k,n])=>btn('l-'+k,'look',k,n,` aria-pressed="${S.layout===k}"`)).join('')}</div><h3>Theme</h3><div class="row" role="group" aria-label="Theme">${THEMES.map(([k,n])=>btn('th-'+k,'theme',k,`<i class="chip theme-${k}"></i>${n}`,` aria-pressed="${S.theme===k}"`,'th')).join('')}</div><p class="soft">The TV and your computer show the same.</p><h2>Troubleshooting</h2><p class="soft">Use Reset when a mod still runs but this page says that nothing is running. It does the same as GTA Reset.elf.</p><div class="row">${btn('reset','ask','reset','Reset',S.phase==='stopping'?' disabled':'')}</div></aside></div>`;
},
updates(){
 const up=fresh(),n=load,wait=S.use!==S.version,idle=S.phase==='idle',B=S.before&&S.before!==S.version?S.before:'',older=B&&newer(S.use,B);
 const head=n?`Installing ${n.version==='from your file'?'your file':'version '+esc(n.version)}`:wait?`Version ${esc(S.use)} is next`:up?`Version ${esc(up.version)} is ready`:found?'You have the newest version':checking?'Looking for a new version':'Updates';
 const text=wait?`You are on ${S.version} now. ${S.use===S.starter?'Start GTA 6 Mod Manager again in Payload Manager to change to it.':idle?'':'Stop the mods first, then change to it here. It is also used the next time you start GTA 6 Mod Manager.'}`
  :`You have GTA 6 Mod Manager ${S.version}. ${up?'The update replaces the whole pack. Your switches and profiles stay.':found===null?'The list of versions on GitHub could not be read. Check the internet connection of '+(onTv?'the PS5, or open this page on your computer.':'this computer.'):''}`;
 return`<div class="two"><div class="stack"><h2>${head}</h2><p>${text}</p>
 ${n?`<div class="prog" role="progressbar" aria-label="Installing"><i id="prog" style="width:${n.at}%"></i></div><p id="doing" role="status">${n.doing}</p>`:
 `<div class="row">${wait&&idle&&S.use!==S.starter?`<button class="btn main big" id="switch" data-a="switch">Change to ${esc(S.use)} now</button>`:''}${up?`<button class="btn main big" id="update" data-a="ask" data-v="update">Update to ${esc(up.version)}</button>`:`<button class="btn" id="check" data-a="check" ${checking?'disabled':''}>Check again</button>`}${wait?`<button class="btn" id="back" data-a="back">Stay on ${S.version}</button>`:B?`<button class="btn" id="back" data-a="ask" data-v="back">${older?'Go back to':'Change to'} ${esc(B)}</button>`:''}</div>
 ${onTv?'':'<label class="file">Or install a file from this computer <input type="file" id="file" accept=".elf"></label>'}`}
 ${up&&up.notes&&up.notes.length?`<h3>New in ${esc(up.version)}</h3><ul>${up.notes.map(x=>`<li>${esc(x)}</li>`).join('')}</ul>`:''}
 <p class="soft">The version you had before is kept, so you can go back if a new one causes trouble.</p></div>
 <aside><h2>How each mod updates</h2><dl>${mods().map(m=>`<dt>${m.n}</dt><dd>${m.in?'With this pack':'In Payload Manager'}</dd>`).join('')}</dl><p class="soft">Kerosene and the other mods of VIModLoader are updated on its own page.</p></aside></div>`;
}};
const D={
reset:()=>`<h2>Reset the mods?</h2><p>Save by hand and close GTA VI first. Reset searches the PS5 for all the mods of this pack and ends them, even when this page says that nothing is running.</p><p>It also ends Leonida and ViceTuner when they are switched on here, so that the next Start loads them fresh. “Stop the mods” leaves them running. ps5debug-NG and VI.QSSR keep running. Your settings and saves stay.</p><div class="row"><button class="btn main" id="d-yes" data-a="reset">GTA VI is closed, reset</button>`,
reorder:()=>`<h2>Change the order?</h2><p>Only the standard order of the pack’s mods is tested. In another order a mod may not load, or GTA VI may crash. Save your game by hand before you try it.</p><p>“Standard order” on the Mods page puts it back.</p><div class="row"><button class="btn main" id="d-yes" data-a="reorder">Change the order</button>`,
add:()=>`<h2>Add a mod</h2>${!offers?`<p>${offerWhy||'Reading Payload Manager’s list'}</p>`:offers.length?`<p>These are in Payload Manager’s list. Choose the one to add.</p><div class="pick">${offers.map((o,i)=>`<button class="btn" id="o-${i}" data-a="add" data-v="${i}">${esc(o.n)}<small>${esc(o.by||o.file)}</small></button>`).join('')}</div>`:'<p>There is nothing else in Payload Manager’s list. Add the mod’s .elf file there first, then come back.</p>'}<div class="row">`,
remove:()=>`<h2>Remove ${by(sel).n}?</h2><p>It is taken out of this list and out of your profiles. It stays in Payload Manager.</p><div class="row"><button class="btn main" id="d-yes" data-a="remove">Remove</button>`,
save:()=>`<h2>Name this profile</h2><label for="pname">It remembers which mods are on and where your added mods start. You can keep the name as it is.</label><input id="pname" maxlength="30" autocomplete="off" value="${free()}"><div class="row"><button class="btn main" id="d-yes" data-a="save">Save</button>`,
drop:()=>`<h2>Delete this profile?</h2><p>The mods stay switched as they are.</p><div class="row"><button class="btn main" id="d-yes" data-a="drop">Delete</button>`,
update:()=>`<h2>Update to ${esc(fresh().version)}?</h2><p>${S.phase==='idle'?'It takes about a minute, and this page opens again by itself.':'The mods that run now stay as they are. The new version is used after you stop them.'} ${S.version} is kept so that you can go back.</p><div class="row"><button class="btn main" id="d-yes" data-a="update">Update</button>`,
back:()=>`<h2>${newer(S.use,S.before)?'Go back':'Change'} to ${esc(S.before)}?</h2><p>${S.before===S.starter?'It is used the next time you start GTA 6 Mod Manager in Payload Manager.':S.phase==='idle'?'This page opens again by itself.':'It is used after you stop the mods.'} Your switches and profiles stay.</p><div class="row"><button class="btn main" id="d-yes" data-a="back">${newer(S.use,S.before)?'Go back':'Change'}</button>`,
stop:()=>`<h2>Stop the mods?</h2><p>Save by hand and close GTA VI first. ${S.added.length?'Your added mods are stopped too, except VI.QSSR. ':''}Leonida, ViceTuner and ps5debug-NG keep running.</p><div class="row"><button class="btn main" id="d-yes" data-a="stop">GTA VI is closed, stop them</button>`};
function free(){let i=1;while(S.profiles.some(p=>p.n==='My profile '+i))++i;return'My profile '+i}
function draw(focus){
 const here=(document.activeElement||document.body).id;
 if(!focus&&here==='port')return; /* somebody types */
 const keep=focus||here,y=scrollY;
 document.title=(lost?'Stopped · ':going||!S?'':TABS.find(t=>t[0]===tab)[1]+' · ')+'GTA 6 Mod Manager';
 $('state').dataset.p=lost?'bad':going||S&&S.phase!=='idle'&&S.phase!=='running'?'warn':S&&S.phase==='running'?'ok':'';$('state').textContent=going?'Changing the version':lost?'Stopped':S?`${S.version} · ${status()}`:'';
 if(going){$('tabs').innerHTML=$('bar').innerHTML='';$('main').innerHTML=`<h2>Changing to version ${esc(going)}</h2><p>This page comes back by itself, in about half a minute at most.</p>`;return}
 if(lost||!S){$('tabs').innerHTML=$('bar').innerHTML='';
  $('main').innerHTML=lost?`<h2>GTA 6 Mod Manager has stopped</h2><p>Start it again in Payload Manager. This page then comes back by itself.</p><p style="color:var(--soft)">What went wrong: ${esc(why)}</p><div class="row"><button class="btn main big" id="retry" data-a="retry">Try again</button></div>`:'<p>Loading</p>';
  if(lost)$('retry').focus({preventScroll:true});return}
 if(S.layout!=='launcher')custom=false;
 const th='theme-'+S.theme,R=document.documentElement;
 if(R.className!==th){R.className=th;const c=document.querySelector('meta[name=theme-color]');if(c)c.content=getComputedStyle(R).getPropertyValue('--surface').trim()} /* the laptop's tab bar follows the theme */
 $('tabs').innerHTML=TABS.map(([k,n])=>`<button role="tab" id="t-${k}" aria-selected="${tab===k}" data-a="tab" data-v="${k}">${n}${k==='updates'&&fresh()?' (1)':''}</button>`).join('');
 $('main').innerHTML=(oops?`<p class="bad-line" role="alert">${esc(oops)}</p>`:S.says?`<p class="say" role="status" style="white-space:pre-line">${esc(S.says)}</p>`:'')+blockedNote()+V[tab]();
 const n=S.on.filter(x=>!gone(x)).length,P=profiles(),cur=S.layout==='launcher'?P[nowAt(P)]:null;
 $('bar').innerHTML=(S.phase==='stopping'?'<button class="btn main big" id="go" disabled>Stopping the mods</button>':S.phase==='idle'?`<button class="btn main big" id="go" data-a="start" ${n?'':'disabled'}>${!n?'No mods are on':cur?`Start ${esc(cur.n)}`:`Start ${n} mod${n>1?'s':''}`}</button>`:`<button class="btn main big" id="go" data-a="ask" data-v="stop">Stop the mods</button>`)+
 `<div class="hint"><span><b>D-pad</b> move</span><span><b>Cross</b> choose</span><span><b>L1</b> back</span></div>`;
 if(!dlg)($(keep)||(pad||!drawn?$('go'):null))?.focus({preventScroll:true}); /* Start has the focus when the page opens */
 drawn=1;settle();
 scrollTo(0,y);
}
function box(){
 $('dialog').innerHTML=dlg?`<div class="veil"><div class="box" role="dialog" aria-modal="true">${D[dlg]()}<button class="btn" id="d-no" data-a="close">Cancel</button></div></div></div>`:'';
 if(dlg)($(dlg==='save'?'d-yes':dlg==='add'&&offers&&offers.length?'o-0':'d-no')).focus(); /* a second press by mistake stops nothing */
}
/* The mods' pages open by themselves, when somebody wants that on this computer.  A browser may refuse it. */
const stored=(k,v)=>{try{if(v===undefined)return localStorage.getItem(k);localStorage.setItem(k,v)}catch(e){}return null};
let autoOpen=!onTv&&stored('pages')==='1',blocked=[];
function blockedNote(){
 const all=S?blocked.map(by).filter(m=>m&&S.mods[m.id]==='runs'):[];
 return all.length?`<div class="say row"><span>Your browser did not let this page open: ${all.map(m=>m.n).join(', ')}. Allow pop-ups for this page in the address bar, and use “Open page” this time.</span><button class="btn" id="seen" data-a="seen">OK</button></div>`:'';
}
function openPage(id){
 const m=by(id);
 if(!autoOpen||!S||!m||S.mods[id]!=='runs'||Date.now()-Number(stored('opened-'+id)||0)<20000)return; /* another tab of this page did it */
 stored('opened-'+id,String(Date.now()));
 const w=window.open(url(m),'gta-'+id);
 if(!w&&!blocked.includes(id)){blocked.push(id);draw()}
}
function openNew(before){
 if(autoOpen&&before)mods().forEach(m=>{if(m.web&&S.mods[m.id]==='runs'&&before.mods[m.id]!=='runs')setTimeout(()=>openPage(m.id),3000)}); /* its page needs a moment */
}
/* XMLHttpRequest, not fetch: the PS5's browser is known to get along with it. */
function ask(how,path,body,then,limit){
 const x=new XMLHttpRequest();x.open(how,path);x.timeout=limit||6000;
 if(how==='POST')x.setRequestHeader('X-GTA-Mod-Pack','1');
 x.onload=()=>then(x.status,x.responseText);x.onerror=()=>then(0,'no connection');x.ontimeout=()=>then(0,'no answer in time');
 x.send(body);
}
let asking=false,why='',misses=0;
function read(then){
 if((asking||load)&&!then)return;
 asking=true;
 ask('GET','/state?'+Date.now(),null,(code,t)=>{
  asking=false;
  if(code===200){
   misses=0;
   const v=JSON.parse(t);
   if(!first)first=v.version;else if(first!==v.version)return location.reload(); /* the page of the other version */
   if(going&&Date.now()-goingAt>2000&&(v.use===v.version||Date.now()-goingAt>45000)){going='';last=''}
   if(t!==last||lost){const before=lost?null:S;S=JSON.parse(t);last=t;if(lost){lost=false;oops='';tab=tabChosen&&!onTv?fromHash():S.phase==='idle'?'mods':'status'}
    openNew(before);
    if(!by(sel))sel=S.order.find(x=>x!=='game');
    if(!before&&S.phase!=='idle'&&!tabChosen)tab='status';
    draw()}
  }else{why=code?'answer '+code:t;if(going&&Date.now()-goingAt<45000)return;going='';if(!lost&&(++misses>2||!S)){lost=true;dlg=null;box();draw()}}
  if(then)then();
 });
}
/* The list and the files are read here, by the browser: it has all that a safe connection needs.  The pack checks the sum. */
function check(){
 if(checking)return;
 checking=true;found=undefined;
 const x=new XMLHttpRequest(),end=text=>{checking=false;if(found===undefined)found=null;sendNote('updates: '+text);if(tab==='updates'&&S&&!dlg)draw()};
 x.open('GET',LIST+'?'+Date.now());x.timeout=20000;
 x.onload=()=>{
  try{const v=x.status===200&&JSON.parse(x.responseText).versions[0];
   if(v&&/^[0-9.]{1,15}$/.test(v.version)&&/^[0-9a-f]{64}$/i.test(v.sha256)&&FROM.test(String(v.url)))found=v}catch(e){}
  end(found?'the newest is '+found.version:'no list, answer '+x.status)};
 x.onerror=()=>end('no connection to GitHub');x.ontimeout=()=>end('no answer from GitHub');
 x.send();
}
function doing(text,at){if(!load)return;load.doing=text;load.at=at;const p=$('prog'),d=$('doing');if(p)p.style.width=at+'%';if(d)d.textContent=text}
function failed(text){load=null;oops=text;last='';if(S)draw();read()}
function install(file,sum){
 doing('Sending it to the PS5',50);
 const x=new XMLHttpRequest();x.open('POST','/install');x.timeout=180000;
 x.setRequestHeader('X-GTA-Mod-Pack','1');if(sum)x.setRequestHeader('X-SHA256',sum);
 x.upload.onprogress=e=>{if(e.lengthComputable)doing(e.loaded<e.total?'Sending it to the PS5':'Checking the file',50+Math.round(e.loaded/e.total*48))};
 x.onload=()=>{
  if(x.status!==200)return failed(x.responseText||'It could not be installed.');
  load=null;last='';read(()=>{if(S.phase==='idle'&&S.use!==S.version)change();else draw('t-updates')})};
 x.onerror=x.ontimeout=()=>failed('The file did not reach the PS5. Nothing was changed. Try again.');
 x.send(file);
}
function change(){
 const to=S.use;oops='';
 if(to===S.starter||S.phase!=='idle')return draw('t-updates');
 going=to;goingAt=Date.now();draw();
 ask('POST','/switch','',(code,t)=>{if(code!==200&&code){going='';oops=t||'That did not work.';last='';read()}else goingAt=Date.now()},40000);
}
function send(path,body,then){
 oops='';
 ask('POST',path,body||'',(code,t)=>{if(code!==200)oops=t||'That did not work.';last='';read(()=>{if(then)then(!oops)})});
}
/* One history entry while something is open for L1 to close: a dialog, Change order, or on the TV a tab other than Mods.
 * When it closes another way (Done, Escape, a tab), the entry is taken back, so the next L1 still does something. */
let guarded=history.state===1,skip=false;
const guard=()=>{if(!guarded){guarded=true;history.pushState(1,'')}};
const settle=()=>{if(dlg||ordering||custom||onTv&&tab!=='mods')guard();else if(guarded){guarded=false;skip=true;history.back()}};
function go(k,focus){tab=k;tabChosen=true;oops='';ordering=false;custom=false;if(!onTv&&fromHash()!==k){if(guarded)location.replace('#'+k);else location.hash=k;guarded=false}draw(focus)}
function close(){dlg=null;box();draw(from)}
/* The chosen one goes past its neighbour.  ps5debug-NG always goes with Malice, and Malice can't come before the game. */
const units=()=>S.order.filter(x=>x!=='debug'),whole=o=>{const all=[];o.forEach(x=>{if(x==='malice')all.push('debug');all.push(x)});return all};
function moved(id,dir){
 const o=units(),i=o.indexOf(id),j=i+dir;
 if(i<0||j<0||j>=o.length)return null;
 o[i]=o[j];o[j]=id;
 return o.indexOf('malice')<o.indexOf('game')?null:whole(o);
}
/* The row has moved, and at the end of the list its arrow is off. */
function follow(focus){
 let b=$(focus);if(b.disabled)b=$((focus.indexOf('up-')?'up-':'down-')+sel);
 b.focus({preventScroll:true});b.scrollIntoView({block:'nearest'});
}
function shift(dir,focus){
 const o=moved(sel,dir);if(!o)return;
 S.order=o;draw(focus);follow(focus);
 send('/on',choice());
}
let offers=null,offerWhy='';
function offer(){
 offers=null;offerWhy='';
 ask('GET','/list?'+Date.now(),null,(code,t)=>{
  if(code===200)offers=JSON.parse(t);else offerWhy=esc(t);
  if(dlg==='add')box();
 },9000);
}
const A={
tab(v){go(v,'t-'+v)},
toggle(v){sel=v;if(v==='debug'||gone(v))return draw('m-'+v);
 const off=!S.qssr.length?[]:v==='tuner'?S.qssr:S.qssr.includes(v)?['tuner']:[]; /* the other one of the two */
 S.on=S.on.includes(v)?S.on.filter(x=>x!==v):S.on.concat(v).filter(x=>!off.includes(x));
 S.on=mods().map(m=>m.id).filter(x=>x==='debug'?S.on.includes('malice'):S.on.includes(x));draw('m-'+v);send('/on',choice())},
profile(v){const p=profiles()[v];S.on=p.on.slice();S.order=p.order.slice();draw(home()?'go':'p-'+v);send('/on',choice())},
custom(){custom=!custom;ordering=false;draw('custom')},
look(v){S.layout=v;custom=false;draw('l-'+v);send('/look',v+' '+S.theme)},
theme(v){S.theme=v;draw('th-'+v);send('/look',S.layout+' '+v)},
/* The warning comes once per visit, then Change order only shows the arrows.  L1 and Escape end it, like Done. */
order(){if(ordering||warned){ordering=!ordering;draw('order')}else A.ask('reorder')},
reorder(){warned=ordering=true;from='order';close()},
usual(){S.order=tidied(S.order);draw('t-mods');send('/on',choice())},
up(v){sel=v;shift(-1,'up-'+v)},down(v){sel=v;shift(1,'down-'+v)},
add(v){const o=offers[v];from='add';dlg=null;box();const had=S.added.map(a=>a.id);send('/add',o.slot,()=>{const n=S.added.find(a=>!had.includes(a.id));if(n){sel=n.id;draw('m-'+n.id);const b=$('m-'+n.id);if(b)b.scrollIntoView({block:'nearest'})}else draw('add')})},
remove(){const v=sel;sel=S.order.find(x=>x!=='game'&&x!==v);from='add';close();send('/remove',v)},
ask(v){from=document.activeElement?.id||'go';dlg=v;guard();if(v==='add')offer();box()},
close,
save(){const n=$('pname').value.trim()||free();from='t-mods';close();send('/profile',n+'\n'+choice(),()=>{const i=profiles().findIndex(p=>p.n===n);$('p-'+i)?.focus()})},
drop(){const p=profiles().find(p=>p.own&&isNow(p));from='t-mods';close();if(p)send('/drop',p.n)},
start(){send('/start','',ok=>{if(ok)go('status','t-status')})},
reset(){from='reset';close();send('/reset','',ok=>{if(ok)go('status','t-status')})},
stop(){from='go';close();send('/stop','',ok=>{if(ok)go('status','go')})},
check(){oops='';check();draw('t-updates')},
update(){
 const v=fresh();close();if(!v)return;
 load={version:v.version,at:0,doing:'Downloading'};oops='';draw('t-updates');
 const x=new XMLHttpRequest();x.open('GET',v.url);x.responseType='arraybuffer';x.timeout=600000;
 x.onprogress=e=>doing('Downloading',Math.min(50,Math.round(e.loaded/(v.size||e.total||11e6)*50)));
 x.onload=()=>x.status===200&&x.response?install(x.response,v.sha256):failed('GitHub did not send the file (answer '+x.status+'). Nothing was changed.');
 x.onerror=x.ontimeout=()=>failed('The download broke off. Nothing was changed. '+(onTv?'You can also update on your computer, on this same page.':'Try again.'));
 x.send();
},
back(){from='t-updates';if(dlg)close();send('/back','',ok=>{if(ok&&S.use!==S.version)change()})},
switch(){change()},
pages(){autoOpen=!autoOpen;stored('pages',autoOpen?'1':'0');draw('pages')},
seen(){blocked=[];draw('t-'+tab)},
retry(){read(()=>{if(lost)draw('retry')})},
auto(){S.by_itself=!S.by_itself;draw('auto');send('/by-itself',S.by_itself?'1':'0')},
closed(){S.stop_on_close=!S.stop_on_close;draw('closed');send('/stop-on-close',S.stop_on_close?'1':'0')},
also(v){const a=S.added.find(a=>a.id===v);if(!a)return;a.also=!a.also;draw('c-'+v);send('/also-stop',v+' '+(a.also?'1':'0'))}
};
/* L1 on the PS5, or a browser's back button: closes what is open, then goes to Mods, and only then leaves. */
addEventListener('popstate',()=>{guarded=false;if(skip)return skip=false;
 if(dlg)close();else if(ordering){ordering=false;draw('order')}
 else if(custom)A.custom();
 else{const k=onTv?'mods':fromHash();if(k!==tab)go(k,'t-'+k)}});
function act(b){if(b&&!b.disabled){if(b.dataset.a){if(b.id)b.focus();A[b.dataset.a](b.dataset.v)}}}
/* The D-pad comes as arrow keys, and Cross as a click where the pointer is.  After the D-pad, Cross means the marked one. */
let pad=false,keyAt=0,px=-1,py=-1,mine=false;
const setPad=on=>{pad=on;document.body.classList.toggle('pad',on)};
setPad(onTv);document.body.classList.toggle('calm',!onTv);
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
/* The mouse has to rest on a row for a moment, so that the way to the panel on the right changes nothing. */
let resting=0,mx=-1,my=-1;
['mousemove','mousedown'].forEach(k=>addEventListener(k,e=>{mx=e.clientX;my=e.clientY},true));
const show=e=>{
 const mouse=e.type==='mouseover';
 if(mouse&&(pad||(e.clientX===mx&&e.clientY===my)))return; /* the page changed under a mouse that stands still */
 clearTimeout(resting);
 const b=e.target.closest?.('.line');if(!b||sel===b.dataset.m)return;
 const pick=()=>{if(tab==='mods'&&!dlg&&$('detail')&&by(b.dataset.m)){sel=b.dataset.m;$('detail').innerHTML=detail()}};
 if(mouse)resting=setTimeout(pick,180);else pick();
};
document.addEventListener('change',e=>{if(e.target.id==='port'){const v=e.target.value.trim();return send('/port',sel+' '+(v||'0'))}const f=e.target.files&&e.target.files[0];if(!f||load)return;load={version:'from your file',at:0,doing:''};oops='';draw('t-updates');install(f,'')});
document.addEventListener('focusin',show);document.addEventListener('mouseover',show);
addEventListener('keydown',e=>{document.body.classList.remove('calm');
 if(e.ctrlKey||e.altKey||e.metaKey)return;
 if(lost){if(/^Arrow/.test(e.key)){e.preventDefault();keyAt=Date.now();setPad(true);$('retry')?.focus()}return}
 if(!S)return;
 const typing=e.target.tagName==='INPUT',k=e.key;
 if(k==='Escape'){if(dlg)close();else if(ordering)A.order();else if(custom)A.custom();else if(tab!=='mods')go('mods','t-mods');return}
 if(typing&&k==='Enter'){e.preventDefault();if(e.target.id==='port')e.target.blur();else A.save();return}
 const dir={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[k];
 if(!dir||(typing&&dir[0]))return;
 e.preventDefault();keyAt=Date.now();setPad(true);move(dir);
});
const zone=e=>e.closest('#tabs,#bar');
function move(dir){
 const root=dlg?$('dialog'):document,here=document.activeElement;
 if(!here||here===document.body||!root.contains(here))return $(dlg?'d-no':'go')?.focus(); /* from nothing: Start, the home of the focus */
 if(dir[0]<0&&here.closest('#detail'))return $('m-'+sel).focus();
 if(dir[0]&&here.id==='go'&&tab==='mods'&&home()){const t=document.querySelectorAll('.tile');return t[Math.max(0,Math.min(t.length-1,nowAt(profiles())+dir[0]))].focus()} /* from Start to the next tile */
 const row=here.closest('.line');
 if(dir[0]&&row&&!dlg){ /* along the row, then to the panel */
  const all=[].slice.call(row.querySelectorAll('button:not(:disabled),a[href]')),to=all[all.indexOf(here)+dir[0]]||(dir[0]>0?$('detail')?.querySelector('button,a[href]'):null);
  if(to)to.focus();
  return;
 }
 const first=$('main').querySelector('button,a[href]');
 if(dir[1]>0&&!dlg&&here.closest('nav')&&first)return first.focus();
 const a=here.getBoundingClientRect();let best,min=1e9;
 for(const x of root.querySelectorAll('button:not(:disabled),a[href],input')){
  if(x===here||!x.offsetParent||dir[0]&&zone(x)!==zone(here))continue;
  const b=x.getBoundingClientRect(),gap=dir[0]?(dir[0]>0?b.left-a.right:a.left-b.right):(dir[1]>0?b.top-a.bottom:a.top-b.bottom);
  if(gap<-4)continue;
  const side=dir[0]?Math.max(0,b.top-a.bottom,a.top-b.bottom):Math.max(0,b.left-a.right,a.left-b.right),off=dir[0]?Math.abs(b.top-a.top):Math.abs(b.left-a.left);
  const s=Math.max(0,gap)+side*3+off*.05;if(s<min)min=s,best=x}
 if(dir[1]<0&&best&&best.closest('nav')&&!here.closest('nav'))best=$('t-'+tab); /* up into the tabs: the open one */
 best?.focus({preventScroll:true});best?.scrollIntoView({block:'nearest'});
}
let ticks=0;
read(()=>{if(S)check()});setInterval(()=>{if(!document.hidden||autoOpen||++ticks%5===0)read()},1000);
sendNote('the script runs');
})();
