// An added mod whose file is gone (#22): /state says so, Start leaves it out and starts the rest, and the TV and the laptop show Missing.
// SHOTS=<dir> saves the screenshots there.
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),assert=require('assert');
const [,,pack]=process.argv,FPS='/tmp/fake/pl/fps.elf',shots=process.env.SHOTS||'/tmp';let P;
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake');
P=cp.spawn(pack,{stdio:['ignore',fs.openSync('/tmp/fake/out','a'),fs.openSync('/tmp/fake/err','a')]});
const b=await chromium.launch(),errs=[];
const open=async(host,width,height)=>{const p=await b.newPage({viewport:{width,height}});p.setDefaultTimeout(4000);p.on('pageerror',e=>errs.push(e.message));await p.goto(`http://${host}:9895/`);await p.waitForTimeout(700);return p};
const tv=await open('127.0.0.1',1540,700),w=t=>tv.waitForTimeout(t),f=()=>tv.evaluate(()=>document.activeElement.id);
const S=()=>tv.evaluate(async()=>(await fetch('/state')).json()),post=(path,body)=>tv.evaluate(async([a,c])=>(await fetch(a,{method:'POST',headers:{'X-GTA-Mod-Pack':'1'},body:c})).status,[path,body]);
const pad=async k=>{for(const x of k.split(' '))await tv.keyboard.press('Arrow'+{U:'Up',D:'Down',L:'Left',R:'Right'}[x])},cross=async()=>{await tv.mouse.down();await tv.mouse.up();await w(300)};
// two added ones: My Mod (no path in the list: never missing) and FPS (its file is there)
assert(await post('/add','local/my-mod')===200&&await post('/add','repo/fps@1')===200);
let s=await S();assert(s.added.length===2&&s.added[1].path===FPS&&!s.added[1].missing&&!s.added[0].missing&&s.added[0].path==='',JSON.stringify(s.added));
fs.rmSync(FPS);s=await S();assert(s.added[1].missing&&!s.added[0].missing&&s.on.includes('x1'),JSON.stringify(s.added));
// the TV: the row says Missing, its switch is off, and Cross on it changes nothing but the details
await w(1500);const row=await tv.innerText('#m-x1');assert(row.includes('Missing')&&row.includes('Its file is gone'),row);
assert(await tv.getAttribute('#m-x1','aria-disabled')==='true'&&await tv.getAttribute('#m-x1','aria-checked')==='false');
assert(!(await tv.innerText('#m-x0')).includes('Missing'));
await tv.focus('#m-x0');await pad('D');assert(await f()==='m-x1',await f());await cross();assert(await f()==='m-x1'&&(await S()).on.includes('x1'));
let d=await tv.innerText('#detail');assert(d.includes('Its file is gone')&&d.includes(FPS)&&d.includes('on a computer'),d);
await pad('R');assert(await f()==='remove',await f());await pad('L');assert(await f()==='m-x1');
await pad('D');assert(await f()!=='m-x1',await f());await pad('U');assert(await f()==='m-x1',await f());
const on=(await S()).on.filter(x=>x!=='x1').length;assert((await tv.innerText('#go'))===`Start ${on} mods`,await tv.innerText('#go'));
await tv.screenshot({path:shots+'/missing-tv.png'});
// the laptop: the same, with Remove and no port field
const lap=await open('127.0.0.2',1300,800);await lap.focus('#m-x1');await lap.waitForTimeout(200);
assert((await lap.innerText('#m-x1')).includes('Missing'));d=await lap.innerText('#detail');
assert(d.includes(FPS)&&!d.includes('on a computer')&&await lap.$('#remove')&&!await lap.$('#port'),d);
await lap.screenshot({path:shots+'/missing-laptop.png'});
// the Launcher's tiles count it out
assert(await post('/look','launcher teal')===200);await w(1500);
const t0=await tv.innerText('#p-0');assert(t0.includes(`${(await S()).added.length+7} mods`)&&!t0.includes('FPS')&&t0.includes('My Mod'),t0);
await tv.screenshot({path:shots+'/missing-tv-launcher.png'});
assert(await post('/look','start teal')===200);
// Start: the rest start, FPS is left out and the log and the Status tab say why
await tv.focus('#go');await tv.click('#go');await w(400);fs.writeFileSync('/tmp/fake/game','');await w(4500);s=await S();
assert(s.phase==='running'&&s.mods.x1==='failed'&&s.mods.x0==='runs',s.phase+' '+JSON.stringify(s.mods)+s.log);
assert(s.log.includes('its file is gone from '+FPS)&&s.says.includes('Not loaded this time: FPS <Counter>.'),s.log+s.says);
const out=fs.readFileSync('/tmp/fake/out','utf8');assert(out.includes('load local/my-mod')&&!out.includes('load repo/fps'),out);
await tv.click('#t-status');await w(300);const st=await tv.innerText('#main');assert(st.includes('File missing'),st);
await tv.screenshot({path:shots+'/missing-tv-status.png'});
// the file back: it is found again at once
fs.writeFileSync(FPS,'');s=await S();assert(!s.added[1].missing);await lap.waitForTimeout(1500);assert(!(await lap.innerText('#m-x1')).includes('Missing'));
assert(!errs.length,errs.join());assert(!/ERROR|runtime error/.test(fs.readFileSync('/tmp/fake/err','utf8')));
console.log('missing: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,900));P&&P.kill();process.exit(1)});
