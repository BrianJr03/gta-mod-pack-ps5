// Added mods and the Updates page, in the browser.  GitHub's answers are made up.
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),crypto=require('crypto'),assert=require('assert');
const [,,pack]=process.argv;let P;const run=()=>{P=cp.spawn(pack,{stdio:['ignore',fs.openSync('/tmp/fake/out','a'),fs.openSync('/tmp/fake/err','a')]})};
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake');run();
const b=await chromium.launch(),p=await b.newPage({viewport:{width:1540,height:700}}),w=t=>p.waitForTimeout(t),T=s=>p.innerText(s),f=()=>p.evaluate(()=>document.activeElement.id),S=()=>p.evaluate(async()=>(await fetch('/state')).json());
p.setDefaultTimeout(4000);p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});
const pad=async k=>{for(const x of k.split(' ')){await p.keyboard.press('Arrow'+{U:'Up',D:'Down',L:'Left',R:'Right'}[x])}},cross=async()=>{await p.mouse.down();await p.mouse.up();await w(300)};
let list={status:404,body:'404'},file=Buffer.from('nothing');
await p.route('https://raw.githubusercontent.com/**',r=>r.request().url().includes('versions.json')?r.fulfill({...list,headers:{'access-control-allow-origin':'*'}}):r.fulfill({body:file,headers:{'access-control-allow-origin':'*'}}));
await w(500);await p.mouse.move(1500,690);await p.goto('http://127.0.0.1:9895/');await w(600);assert(await p.title()==='Mods · GTA 6 Mod Manager');
// add two, with the D-pad
await pad('D');await p.focus('#add');await pad('U');await p.focus('#add');await cross();assert(await f()==='o-0',await f());const box=await T('.box');assert(box.includes('My Mod_v1.2')&&box.includes('FPS <Counter>')&&!box.includes('GTA Mod Pack')&&!box.includes('GTA6 MM')&&!box.includes('GTA 6 Mod Manager')&&!box.includes('leonida'),box);
await p.screenshot({path:'/tmp/a1.png'});await cross();assert(await f()==='m-x0',await f());let s=await S();assert(s.on.includes('x0')&&s.order.join().endsWith('sliders,x0'));
await w(700);await p.mouse.move(700,300);await w(50);await p.mouse.move(400,200);await p.click('#add');await w(300);await p.click('#o-0');await w(400);s=await S();assert(s.added.length===2&&s.added[1].n==='FPS <Counter>');
await p.click('#add');await w(300);assert((await T('.box')).includes('nothing else'));await p.click('#d-no');
// move x0 before Malice, with the D-pad: the row moves, and the mark stays on its arrow.  The arrows come with Change order.
await p.focus('#order');await p.keyboard.press('Enter');await w(200);assert(await f()==='d-no');await pad('L');await p.keyboard.press('Enter');await w(200);assert(await f()==='order'&&await p.$('#up-x0'),await f());
await p.focus('#m-x0');await pad('D');await pad('U');assert(await f()==='m-x0');await pad('R');assert(await f()==='up-x0',await f());await cross();await cross();await cross();s=await S();assert(s.order.join()==='tuner,leonida,vimod,replay,game,x0,debug,malice,shortcuts,sliders,x1'&&await f()==='up-x0',s.order.join());
await p.screenshot({path:'/tmp/a2.png'});assert((await T('#detail')).includes('after your save'));await cross();s=await S();assert(s.order.indexOf('x0')<s.order.indexOf('game')&&(await T('#detail')).includes('before GTA VI'));
await pad('R');assert(await f()==='down-x0',await f());await cross();await cross();assert((await S()).order.join().includes('malice,x0'));await pad('R');assert(await f()==='remove',await f());await pad('L');assert(await f()==='m-x0');
await pad('R U');assert(await f()==='down-malice',await f());
// the pack's own: a warning first, then freely, and back
const core=async()=>(await S()).order.filter(x=>x[0]!=='x').join(),USUAL='tuner,leonida,vimod,replay,game,debug,malice,shortcuts,sliders',mouse=async()=>{await w(700);await p.mouse.move(700,300);await w(50);await p.mouse.move(400,200)};
await mouse();assert(await p.isDisabled('#up-malice')&&await p.isDisabled('#up-tuner')&&!await p.$('#up-debug')&&!await p.isDisabled('#down-malice'));
await p.click('#up-vimod');await w(300);assert((await core()).startsWith('tuner,vimod,leonida')&&await f()==='up-vimod');assert(await p.$('#usual')&&await p.getAttribute('#p-0','aria-pressed')==='false');await p.screenshot({path:'/tmp/b2.png'});
await p.click('#up-vimod');await w(300);assert(!await p.$('.veil')&&(await core()).startsWith('vimod,tuner')&&await f()==='down-vimod',await f());
await p.click('#m-vimod');await w(200);assert(!await p.$('#usual'));await p.click('#m-vimod');await w(200);for(let i=0;i<3;++i)await p.click('#up-sliders');await w(300);assert((await core()).endsWith('game,sliders,debug,malice,shortcuts'),await core());
const x0=(await S()).order;await p.click('#usual');await w(300);assert(await core()===USUAL&&!await p.$('#usual')&&(await S()).order.join().includes('malice,x0'),(await S()).order.join()+' was '+x0);
// the mouse: resting on a row shows it, passing over others does not
const at=async q=>{const r=await (await p.$(q)).boundingBox();return[r.x+r.width/2,r.y+r.height/2]};let[x,y]=await at('#m-vimod');await p.mouse.move(x,y);await w(350);assert((await T('#detail h2'))==='VIModLoader');
const[tx,ty]=await at('#detail dl');await p.mouse.move(tx,ty,{steps:12});await w(350);assert((await T('#detail h2'))==='VIModLoader',await T('#detail h2'));
// a profile keeps the place
await w(700);await p.mouse.move(700,300);await w(50);await p.mouse.move(400,200);await p.click('#save');await p.click('#d-yes');await w(500);s=await S();if(!s.profiles[0])console.log(await T('body'));assert(s.profiles[0].order.join().includes('malice,x0')&&s.profiles[0].on.includes('x1'));
await p.click('#m-x1');await w(200);await p.click('#up-x0');await w(300);assert(await p.$('#save'));await p.click('#p-2');await w(300);s=await S();assert(s.on.includes('x1')&&s.order.join().includes('malice,x0'));assert(await p.getAttribute('#p-2','aria-pressed')==='true');
// start, stop: the added one that is known ends too
await p.click('#go');await w(400);fs.writeFileSync('/tmp/fake/game','');await w(4500);s=await S();assert(s.phase==='running'&&s.mods.x0==='runs',s.phase+s.log);await p.screenshot({path:'/tmp/a3.png'});
let out=fs.readFileSync('/tmp/fake/out','utf8').replace(/\n/g,' ');assert(out.includes('start 2 load local/my-mod start 3 load repo/fps%401 start 4'),out);
await p.click('#t-mods');await p.focus('#m-x0');await p.click('#remove');await p.click('#d-yes');await w(300);assert((await T('#main')).includes('Stop the mods first'));
fs.unlinkSync('/tmp/fake/game');await p.click('#go');await p.click('#d-yes');await w(1500);assert((await S()).phase==='idle');out=fs.readFileSync('/tmp/fake/out','utf8');assert(out.split('stopped 77').length===2,out);
// Reset: refused while the game is open, and it works when the page knows of nothing
await p.click('#t-settings');fs.writeFileSync('/tmp/fake/game','');await p.click('#reset');await w(200);assert(await f()==='d-no');await p.screenshot({path:'/tmp/r1.png'});await p.click('#d-yes');await w(400);assert((await T('#main')).includes('GTA VI is open')&&(await S()).phase==='idle');
fs.unlinkSync('/tmp/fake/game');await p.click('#reset');await p.click('#d-yes');await w(1700);s=await S();assert(s.phase==='idle'&&s.says.includes('mods are stopped')&&(await T('#main')).includes('mods are stopped'),s.phase+s.says);await p.screenshot({path:'/tmp/r2.png'});
P.kill();run();await w(4500);s=await S();assert(s.added.length===2&&s.order.join().includes('malice,x0')&&s.profiles[0].order.join().includes('malice,x0'));
await p.click('#t-mods');await p.focus('#m-x0');await p.click('#remove');await p.click('#d-yes');await w(400);s=await S();assert(s.added.length===1&&!s.profiles[0].order.includes('x0')&&!s.on.includes('x0'));
// updates
await p.click('#t-updates');await w(200);assert((await T('#main')).includes('could not be read'),await T('#main'));await p.screenshot({path:'/tmp/a4.png'});
file=Buffer.concat([Buffer.from('\x7fELF','latin1'),Buffer.alloc(9e6,7),Buffer.from('GTA-MOD-PACK-VERSION=9.10\0'),Buffer.alloc(100)]);
const v={version:'9.10',sha256:crypto.createHash('sha256').update(file).digest('hex'),size:file.length,url:'https://raw.githubusercontent.com/BrianJr03/gta6-mod-manager-ps5/v9.10/GTA%20Mod%20Pack.elf',notes:['One <thing>','Another']};
list={status:200,body:JSON.stringify({versions:[{...v,url:'https://evil.example/x'}]})};await p.click('#check');await w(300);assert(!await p.$('#update'));
list={status:200,body:JSON.stringify({versions:[{...v,url:v.url.replace('mod-manager','mod-pack')}]})};await p.click('#check');await w(300);assert(await p.$('#update'));
/* an update is on offer now, so Check again is gone: reload to check the new name */list={status:200,body:JSON.stringify({versions:[v]})};await p.reload();await w(1500);await p.mouse.move(5,5);await p.mouse.move(300,300);/* the TV opens in D-pad mode */await p.click('#t-updates');await w(300);assert((await T('#t-updates')).includes('(1)')&&(await T('#main')).includes('One <thing>'));await p.screenshot({path:'/tmp/a5.png'});
await p.click('#update');await p.screenshot({path:'/tmp/a6.png'});const good=file;file=Buffer.concat([good.subarray(0,99),good.subarray(100)]);await p.click('#d-yes');await p.waitForFunction(()=>document.body.innerText.includes('did not arrive whole'),null,{timeout:9000});
file=good;await p.click('#update');await p.click('#d-yes');await p.waitForSelector('#switch',{timeout:12000});await w(500);s=await S();assert(s.use==='9.10'&&s.before==='3.25.1');
/* this made-up pack has no ELF loader, so it stays */assert((await T('#main')).includes('ELF loader does not answer')&&await p.$('#switch'),await T('#main'));await p.screenshot({path:'/tmp/a7.png'});
await p.click('#back');await w(400);assert((await S()).use==='3.25.1');assert((await T('#main')).includes('Change to 9.10'));
await p.setViewportSize({width:390,height:800});await w(200);assert(await p.evaluate(()=>document.documentElement.scrollWidth)<=390);await p.click('#t-mods');await w(200);assert(await p.evaluate(()=>document.documentElement.scrollWidth)<=390);
assert(!/ERROR|runtime error/.test(fs.readFileSync('/tmp/fake/err','utf8')));console.log('added, updates: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,900));P&&P.kill();process.exit(1)})
