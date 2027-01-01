// The page at the size of the PS5's browser, with arrow keys for the D-pad and a click of a pointer that lies elsewhere for Cross.
const {chromium}=require('playwright'),fs=require('fs'),assert=require('assert');
(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1540,height:700}});p.setDefaultTimeout(4000);
p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});
const U='http://127.0.0.1:9895/',f=()=>p.evaluate(()=>document.activeElement.id),S=()=>p.evaluate(async()=>(await fetch('/state')).json()),w=t=>p.waitForTimeout(t);
const pad=async k=>{for(const x of k.split(' ')){await p.keyboard.press('Arrow'+{U:'Up',D:'Down',L:'Left',R:'Right'}[x])}};
const cross=async()=>{await p.mouse.down();await p.mouse.up();await w(250)};
await p.mouse.move(1500,690);await p.goto(U);await w(600);await p.screenshot({path:'/tmp/p1.png'});
console.log('needs scrolling:',await p.evaluate(()=>document.documentElement.scrollHeight-innerHeight));
assert(await f()==='go','Start first: '+await f());assert(await p.title()==='Mods · GTA 6 Mod Manager',await p.title());   // 0 presses to Start
await pad('R L');assert(await f()==='go','Left and Right stay in the bar');await pad('U');assert(await f()==='m-sliders',await f());await pad('U U');assert(await f()==='m-malice',await f());await cross();let s=await S();assert(!s.on.includes('malice')&&!s.on.includes('debug')&&s.phase==='idle');assert(await f()==='m-malice');
assert(!await p.$('#src'),'no GitHub link on the TV');assert((await p.textContent('#detail')).includes('Bryce4643'),'the credit stays on the TV');await pad('R R R R');assert(await f()!=='src');
for(let i=0;i<3&&await f()!=='m-malice';++i)await pad('L');assert(await f()==='m-malice');
// two groups, one stop per row; Change order shows the arrows, warns once, and L1 or Escape ends it
assert((await p.$$eval('.list h3',h=>h.map(x=>x.textContent))).join()==='Before GTA VI,After your save loads');assert(!await p.$('.arrow:not(.open)')&&!await p.$('.pin'));
// #17: Add a mod keeps the same focus ring as any button, its own border doesn't replace it
const ring=async id=>{await p.focus('#'+id);return p.evaluate(()=>getComputedStyle(document.activeElement).boxShadow)},r0=await ring('order');
assert(r0.includes('rgb(255, 111, 97)')&&await ring('add')===r0,'the ring on Add a mod: '+await ring('add'));await p.focus('#m-malice');
await pad('U U U U U');assert(await f()==='m-tuner',await f());await pad('U');assert(await f()==='order',await f());await cross();assert(await f()==='d-no'&&(await p.innerText('.box')).includes('may crash'));
await cross();assert(!await p.$('.veil')&&!await p.$('#up-vimod')&&await f()==='order',await f());
await cross();await pad('L');assert(await f()==='d-yes');await cross();assert(await f()==='order'&&await p.textContent('#order')==='Done'&&await p.$('#up-vimod')&&await p.$('.pin'),await f());
console.log('needs scrolling, in Change order:',await p.evaluate(()=>document.documentElement.scrollHeight-innerHeight));await p.screenshot({path:'/tmp/p7.png'});
await pad('D');assert(await f()==='m-tuner');await pad('R');assert(await f()==='down-tuner',await f());await pad('D');assert(await f()==='down-leonida',await f());
await p.goBack();await w(300);assert(p.url()===U&&!await p.$('#up-vimod')&&await f()==='order','L1 ends Change order: '+await f());
await cross();assert(!await p.$('.veil')&&await p.$('#up-vimod'),'warned once');await p.keyboard.press('Escape');await w(100);assert(!await p.$('#up-vimod')&&await f()==='order');
const H=()=>p.evaluate(()=>history.state);await w(200);assert(await H()===null,'Escape takes its history entry back');await cross();assert(await H()===1);await cross();await w(200);assert(!await p.$('#up-vimod')&&await H()===null,'so does Done');
await p.focus('#m-malice');
await pad('U U U U U U');console.log('above the list:',await f());
await p.reload();await w(500);s=await S();assert(!s.on.includes('malice'));                                  // Triangle: nothing lost
const reach=new Set();for(const k of['D','D','D','D','D','D','D','D','D','D','R','L','U','U','U','U','U','U','U','U','U','U','R','R','U','R','R']){await pad(k);reach.add(await f())}console.log('reached:',[...reach].join(' '));
await p.focus('#save');await pad('R');await p.focus('#save');await pad('L');await p.focus('#save');await cross();assert(await f()==='d-yes');await cross();s=await S();assert(s.profiles.length===1&&s.profiles[0].n==='My profile 1');
await pad('D D D D D D D D D D D');console.log('bottom:',await f());await p.focus('#go');await cross();s=await S();assert(s.phase==='starting');await w(300);
await cross();await cross();assert((await S()).phase==='starting');                                             // again and again: nothing twice
await w(900);await p.screenshot({path:'/tmp/p2.png'});await p.reload();await w(600);assert((await S()).phase==='starting');assert(await p.getAttribute('#t-status','aria-selected')==='true');
await p.click('#go');await w(100);assert(await f()==='d-no');await p.screenshot({path:'/tmp/p3.png'});await p.goBack();await w(300);assert(!await p.$('.veil'));assert(p.url()===U);   // L1 closes the box
await p.click('#t-status');await p.goBack();await w(300);assert(await p.getAttribute('#t-mods','aria-selected')==='true'&&p.url()===U);
await p.click('#t-status');await p.keyboard.press('Escape');await w(300);await p.goBack();await w(300);assert(p.url()!==U,'L1 at Mods after Escape leaves the page');  // close > end Change order > Mods > leave
await p.goto(U);await w(600);assert(await p.getAttribute('#t-status','aria-selected')==='true'&&await H()===1,'opened on Status, L1 goes to Mods');await p.goBack();await w(300);assert(await p.getAttribute('#t-mods','aria-selected')==='true');await p.mouse.move(5,5);await p.mouse.move(300,300);
fs.writeFileSync('/tmp/fake/malice-fails','');await p.click('#p-0');await w(300);await p.screenshot({path:'/tmp/p4.png'});
await p.click('#t-status');await p.click('#go');await p.click('#d-yes');await w(2200);assert((await S()).phase==='idle');
await p.click('#go');await w(600);fs.writeFileSync('/tmp/fake/game','');await w(3500);await p.screenshot({path:'/tmp/p5.png'});assert((await S()).phase==='running');
await p.setViewportSize({width:390,height:800});await p.click('#t-mods');await w(200);assert(await p.evaluate(()=>document.documentElement.scrollWidth)<=390);await p.screenshot({path:'/tmp/p6.png'});
console.log('page: all ok');await b.close()})().catch(e=>{console.log(e.message.slice(0,400),e.stack.split('\n')[1]);process.exit(1)})
