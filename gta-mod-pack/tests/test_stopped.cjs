// The stopped screen on the TV: Try again has the focus, the D-pad stays on it, and Cross brings the page back once the pack answers.
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),assert=require('assert'),pack=process.argv[2];let P;const run=()=>{P=cp.spawn(pack,{stdio:'ignore'})};
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake');run();
const b=await chromium.launch(),p=await b.newPage({viewport:{width:1540,height:700}}),w=t=>p.waitForTimeout(t),T=s=>p.innerText(s),f=()=>p.evaluate(()=>document.activeElement.id);p.setDefaultTimeout(4000);
p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});
const pad=async k=>{for(const x of k.split(' '))await p.keyboard.press({U:'ArrowUp',D:'ArrowDown',L:'ArrowLeft',R:'ArrowRight'}[x]);await w(150)},cross=async()=>{await p.mouse.down();await p.mouse.up();await w(250)};
await w(600);await p.goto('http://127.0.0.1:9895/');await w(600);assert(await p.$('#go'));
P.kill('SIGKILL');await w(4500);assert((await T('#main')).includes('has stopped'));assert(await f()==='retry',await f());assert(await p.title()==='Stopped · GTA 6 Mod Manager');await p.screenshot({path:'/tmp/stopped.png'});
await pad('U D L R D D');assert(await f()==='retry',await f());assert(await p.evaluate(()=>document.body.classList.contains('pad')));
await p.evaluate(()=>document.activeElement.blur());await pad('D');assert(await f()==='retry','back from nothing: '+await f());
await cross();assert((await T('#main')).includes('has stopped')&&await f()==='retry','still stopped: '+await f());       // the pack is still gone
await p.evaluate(()=>Object.defineProperty(document,'hidden',{get:()=>true}));                                          // polls only every 5 s now
await p.waitForRequest(r=>r.url().includes('/state?'),{timeout:6000});run();await w(800);                              // so none comes before Cross
await cross();await w(600);assert(!(await T('#main')).includes('has stopped'),'back after Cross');assert((await T('#state')).includes('Nothing is running'));
assert(await f()==='go',await f());assert(await p.getAttribute('#t-mods','aria-selected')==='true');
console.log('stopped: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,700));P&&P.kill();process.exit(1)})
