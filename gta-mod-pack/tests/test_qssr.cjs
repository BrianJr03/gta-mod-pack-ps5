// ViceTuner and VI.QSSR (#34): switched off once when both are on, one at a time after that (the switch, /on, profiles),
// the notes on both rows on the TV and the laptop, and the Restart note while ViceTuner still runs.  SHOTS=<dir> saves the screenshots there.
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),assert=require('assert');
const [,,pack]=process.argv,shots=process.env.SHOTS||'/tmp',SET='/tmp/fake/log/settings.txt';let P;
const run=()=>{P=cp.spawn(pack,{env:{...process.env,TUNER:'1'},stdio:['ignore',fs.openSync('/tmp/fake/out','a'),fs.openSync('/tmp/fake/err','a')]})};
const wait=t=>new Promise(r=>setTimeout(r,t));
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake/log',{recursive:true});
// settings of an older version: both on, in the switches and in a profile
fs.writeFileSync(SET,'mod=0|local/qssr|vi-qssr.elf|VI.QSSR\non=replay,sliders,shortcuts,vimod,malice,leonida,tuner,debug,x0\norder=\nby_itself=0\nprofile=Both|tuner,x0,replay\nprofile_order=\n');
run();await wait(900);
const b=await chromium.launch(),errs=[];
const open=async(host,width,height)=>{const p=await b.newPage({viewport:{width,height}});p.setDefaultTimeout(4000);p.on('pageerror',e=>errs.push(e.message));await p.goto(`http://${host}:9895/`);await p.waitForTimeout(700);return p};
const tv=await open('127.0.0.1',1540,700),w=t=>tv.waitForTimeout(t),f=()=>tv.evaluate(()=>document.activeElement.id);
const S=()=>tv.evaluate(async()=>(await fetch('/state')).json()),post=(path,body)=>tv.evaluate(async([a,c])=>(await fetch(a,{method:'POST',headers:{'X-GTA-Mod-Pack':'1'},body:c})).status,[path,body]);
const on=async()=>(await S()).on.filter(x=>x==='tuner'||x==='x0').join();
const cross=async()=>{await tv.mouse.down();await tv.mouse.up();await w(300)};
// the default: ViceTuner off, once, saved
let s=await S();assert(s.qssr.join()==='x0'&&!s.unlisted.includes('tuner'),JSON.stringify(s));
assert(s.on.includes('x0')&&!s.on.includes('tuner')&&s.on.length===8,s.on.join());
assert(s.profiles[0].on.join()==='replay,x0',s.profiles[0].on.join());
let text=fs.readFileSync(SET,'utf8');assert(/^on=.*x0/m.test(text)&&!/^on=.*tuner/m.test(text)&&/^profile=Both\|replay,x0$/m.test(text),text);
// the switch: ViceTuner on turns QSSR off, and that is kept after a restart of the pack
await post('/on',s.on.concat('tuner').join()+'\n'+s.order.join());assert(await on()==='tuner',await on());
P.kill();await wait(400);run();await wait(900);assert(await on()==='tuner','fought back: '+await on());
// radio on /on: QSSR on turns ViceTuner off, both off is fine, ViceTuner alone stays
s=await S();await post('/on',s.on.concat('x0').join());assert(await on()==='x0',await on());
s=await S();await post('/on',s.on.filter(x=>x!=='x0').join());assert(await on()==='',await on());
s=await S();await post('/on',s.on.concat('tuner').join());assert(await on()==='tuner',await on());
// profiles: saving or picking one with both on keeps QSSR
assert(await post('/profile','Mine\ntuner,x0,sliders')===200);s=await S();assert(s.profiles.find(p=>p.n==='Mine').on.join()==='sliders,x0',JSON.stringify(s.profiles));
await post('/on','tuner,x0,replay');assert(await on()==='x0',await on());
// the TV: the notes on both rows, and the switch works the same from the page
await post('/on','replay,x0');await tv.reload();await w(900);
assert((await tv.innerText('#m-tuner')).includes('Off, because VI.QSSR is on. ViceTuner stops QSSR.'),await tv.innerText('#m-tuner'));
assert((await tv.innerText('#m-x0')).includes('On, so ViceTuner stays off'),await tv.innerText('#m-x0'));
await tv.screenshot({path:shots+'/qssr-tv.png'});
await tv.focus('#m-tuner');await cross();assert(await f()==='m-tuner',await f());
assert((await tv.getAttribute('#m-x0','aria-checked'))==='false'&&(await tv.getAttribute('#m-tuner','aria-checked'))==='true');
await w(500);assert(await on()==='tuner',await on());
assert((await tv.innerText('#m-x0')).includes('Off, because ViceTuner is on. ViceTuner stops QSSR.'),await tv.innerText('#m-x0'));
await tv.focus('#m-x0');await cross();await w(500);assert(await on()==='x0',await on());
// the laptop shows the same
const lap=await open('127.0.0.2',1300,800);assert((await lap.innerText('#m-tuner')).includes('Off, because VI.QSSR is on.'));
await lap.screenshot({path:shots+'/qssr-laptop.png'});
// the Launcher: "Everything" leaves ViceTuner out, and picking it keeps QSSR
assert(await post('/look','launcher teal')===200);await w(1500);
const t0=await tv.innerText('#p-0');assert(t0.includes('VI.QSSR')&&!t0.includes('ViceTuner'),t0);
await tv.focus('#p-0');await cross();await w(500);s=await S();assert(s.on.includes('x0')&&!s.on.includes('tuner')&&s.on.includes('replay'),s.on.join());
assert(await post('/look','start teal')===200);
// ViceTuner still runs after Stop: the page says to Restart the PS5
await post('/on','tuner');assert(await post('/start','')===200);
for(let i=0;i<60&&(await S()).phase!=='running';++i)await w(200);s=await S();assert(s.phase==='running'&&s.mods.tuner==='runs'&&s.tuner_runs,JSON.stringify(s.mods)+s.tuner_runs);
assert(await post('/stop','')===200);for(let i=0;i<60&&(await S()).phase!=='idle';++i)await w(200);
s=await S();await post('/on','x0');await w(1500);assert(await on()==='x0');
const main=await tv.innerText('#main');assert(main.includes('Restart the PS5')&&!/rest mode/i.test(main),main);
await tv.screenshot({path:shots+'/qssr-restart.png'});
// and none while QSSR is off
await post('/on','tuner');await w(1200);assert(!(await tv.innerText('#main')).includes('Restart the PS5'));
assert(!errs.length,errs.join());assert(!/ERROR|runtime error/.test(fs.readFileSync('/tmp/fake/err','utf8')));
console.log('qssr: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,900));P&&P.kill();process.exit(1)});
