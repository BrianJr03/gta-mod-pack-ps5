// The links to the mods' pages, and opening them by themselves, as on a computer in the network (127.0.0.2).
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),assert=require('assert'),pack=process.argv[2];let P;
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake');P=cp.spawn(pack,{stdio:'ignore'});
const b=await chromium.launch({args:['--disable-popup-blocking']}),c=await b.newContext({viewport:{width:1300,height:800}}),p=await c.newPage(),w=t=>p.waitForTimeout(t),T=s=>p.innerText(s),U='http://127.0.0.2:9895/';p.setDefaultTimeout(4000);
p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});const opened=[];c.on('page',x=>opened.push(x));
await c.route(u=>u.port!=='9895',r=>r.request().url().startsWith('https')?r.abort():r.fulfill({body:'a page',contentType:'text/html'}));
const S=()=>p.evaluate(async()=>(await fetch('/state')).json()),stop=async()=>{fs.unlinkSync('/tmp/fake/game');await p.click('#go');await p.click('#d-yes');await w(1700);assert((await S()).phase==='idle')},start=async()=>{await p.click('#go');await w(500);fs.writeFileSync('/tmp/fake/game','');await w(1800);assert((await S()).phase==='running')};
await w(600);await p.goto(U);await w(500);
await p.click('#add');await w(300);await p.click('#o-0');await w(400);await p.fill('#port','8097');await w(1200);assert(await p.inputValue('#port')==='8097');await p.keyboard.press('Enter');await w(400);let s=await S();assert(s.added[0].port===8097&&!s.profiles.length);
await start();assert(await p.$('#s-replay')&&await p.$('#s-sliders')&&!await p.$('#s-vimod'));await p.screenshot({path:'/tmp/g1.png'});await w(3500);assert(!opened.length,'nothing by itself');       // the usual: links only
await p.click('#t-mods');await w(200);assert(await p.getAttribute('#w-x0','href')==='http://127.0.0.2:8097/');await p.screenshot({path:'/tmp/g2.png'});
await p.click('#w-replay');await w(500);assert(opened.length===1&&opened[0].url()==='http://127.0.0.2:9896/');await opened[0].close();assert(p.url()===U+'#mods',p.url());
await stop();await p.click('#t-settings');await w(200);await p.click('#pages');await w(200);assert(await p.getAttribute('#pages','aria-checked')==='true');await p.screenshot({path:'/tmp/g3.png'});
opened.length=0;await start();await w(3600);let urls=opened.map(x=>x.url()).sort().join();assert(urls==='http://127.0.0.2:8097/,http://127.0.0.2:9896/,http://127.0.0.2:9897/',urls);
await p.reload();await w(4000);assert(opened.length===3,'not again');for(const x of opened)await x.close();await stop();
await p.evaluate(()=>{window.open=()=>null;for(const k of Object.keys(localStorage))if(k.startsWith('opened'))localStorage.removeItem(k)});opened.length=0;await start();await w(3600);assert((await T('#main')).includes('did not let this page open'));await p.screenshot({path:'/tmp/g4.png'});await p.click('#seen');await w(200);assert(!(await T('#main')).includes('did not let'));
await p.setViewportSize({width:390,height:800});for(const t of['mods','status','updates','settings']){await p.click('#t-'+t);await w(150);assert(await p.evaluate(()=>document.documentElement.scrollWidth)<=390,t)}await p.click('#t-mods');await w(100);await p.screenshot({path:'/tmp/g5.png'});await p.setViewportSize({width:1300,height:800});
// each tab has its own address on a computer: opened from a link, back and forward, Escape, reload, and the title follows
const q=await c.newPage(),on=async(x,k)=>await x.getAttribute('#t-'+k,'aria-selected')==='true',qf=()=>q.evaluate(()=>document.activeElement.id);await q.goto(U+'#updates');await q.waitForTimeout(600);
assert(await on(q,'updates')&&await q.title()==='Updates · GTA 6 Mod Manager'&&await qf()==='go',await q.title()+' '+await qf());
assert(await q.evaluate(()=>getComputedStyle(document.getElementById('go')).boxShadow)==='none','no ring on Start with the mouse');
await q.click('#t-settings');await w(150);assert(q.url()===U+'#settings'&&await q.title()==='Settings · GTA 6 Mod Manager'&&await q.$('#auto')&&await q.$('#reset'));
await q.goBack();await w(200);assert(await on(q,'updates')&&q.url()===U+'#updates');await q.goForward();await w(200);assert(await on(q,'settings'),'forward');
await q.click('#reset');await w(150);assert(await q.$('.veil'));await q.goBack();await w(200);assert(!await q.$('.veil')&&await on(q,'settings')&&q.url()===U+'#settings','back closes the box first');
await q.keyboard.press('Escape');await w(150);assert(await on(q,'mods')&&q.url()===U+'#mods'&&await q.title()==='Mods · GTA 6 Mod Manager');
await q.click('#t-status');await q.reload();await q.waitForTimeout(600);assert(await on(q,'status')&&await q.title()==='Status · GTA 6 Mod Manager','reload keeps the tab');await q.close();
await p.setViewportSize({width:1540,height:700});
const tv=await c.newPage();await tv.goto('http://127.0.0.1:9895/#settings');await tv.waitForTimeout(500);assert(!await on(tv,'settings')&&await tv.evaluate(()=>document.activeElement.id)==='go'&&await tv.evaluate(()=>document.body.className)==='pad','the TV opens as always, in D-pad mode');
await tv.mouse.move(5,5);await tv.mouse.move(300,300);
await tv.click('#t-updates');assert(tv.url().endsWith(':9895/#settings'),'the TV keeps no tab in the address');await tv.click('#t-settings');assert(await tv.$('#auto')&&await tv.$('#reset'));assert(!await tv.$('#pages')&&(await tv.innerText('#main')).includes('On a computer'));await tv.click('#t-mods');assert(await tv.getAttribute('#w-replay','target')===null);
await tv.focus('#m-replay');await tv.keyboard.press('ArrowRight');assert(await tv.evaluate(()=>document.activeElement.id)==='w-replay');await tv.screenshot({path:'/tmp/g6.png'});
// Stop the mods when GTA VI closes (#32): under Start by itself on Settings, by D-pad, saved on the PS5; a switch for the added mod, on as Reset has it
const tv2=await c.newPage(),tf=()=>tv2.evaluate(()=>document.activeElement.id);await tv2.goto('http://127.0.0.1:9895/');await tv2.waitForTimeout(500);await tv2.mouse.move(5,5);await tv2.mouse.move(300,300);await tv2.click('#t-settings');await tv2.waitForTimeout(200);await tv2.focus('#auto');await tv2.keyboard.press('ArrowDown');assert(await tf()==='closed','Down from Start by itself: '+await tf());
await tv2.keyboard.press('Enter');await tv2.waitForTimeout(400);assert(await tf()==='closed'&&await tv2.getAttribute('#closed','aria-checked')==='true'&&(await S()).stop_on_close&&await tv2.getAttribute('#c-x0','aria-checked')==='true');await tv2.screenshot({path:'/tmp/g7.png'});
await tv2.keyboard.press('ArrowDown');assert(await tf()==='c-x0','Down to the added mod: '+await tf());await tv2.keyboard.press('Enter');await tv2.waitForTimeout(400);assert(!(await S()).added[0].also&&await tf()==='c-x0');
await tv2.keyboard.press('Enter');await tv2.waitForTimeout(400);assert((await S()).added[0].also);
await tv2.keyboard.press('ArrowUp');assert(await tf()==='closed');await tv2.keyboard.press('ArrowUp');assert(await tf()==='auto');await tv2.keyboard.press('ArrowDown');await tv2.keyboard.press('Enter');await tv2.waitForTimeout(400);assert(!(await S()).stop_on_close&&await tf()==='closed');
await p.goto(U+'#mods');await w(500);await p.focus('#m-malice');await w(300);assert((await p.textContent('#src')).includes('Bryce4643'));assert((await p.getAttribute('#src','href')).endsWith('Malice-Menu-and-QoL-Enhancements'),'the laptop keeps the credit link');
console.log('pages: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,700));P&&P.kill();process.exit(1)})
